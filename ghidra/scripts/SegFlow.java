import ghidra.program.model.address.*;
import ghidra.program.model.lang.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.scalar.Scalar;
import ghidra.program.model.symbol.*;
import java.math.BigInteger;
import java.util.*;

/** Value of DS at every instruction of hand-written code: forward data flow over registers and pushed values, carried into callees.
    The decompiler takes the segment of a near pointer from the DS value stored in the program context at that instruction. */
class SegFlow {
  static final int UNKNOWN = -1, ENTRY = -2, ENTRY_ES = -3;           // ENTRY: DS as the caller left it
  static final List<String> R = List.of("AX", "BX", "CX", "DX", "SI", "DI", "BP", "ES", "DS");
  static final int DS = 8, ES = 7;
  static class St {
    int[] r = new int[9];
    ArrayList<Integer> stack = new ArrayList<>();                     // null-free; cleared when it cannot be followed
    boolean lost;
    St() { Arrays.fill(r, UNKNOWN); }
    St copy() { St s = new St(); s.r = r.clone(); s.stack = new ArrayList<>(stack); s.lost = lost; return s; }
    boolean join(St o) {
      boolean ch = false;
      for (int i = 0; i < 9; i++) if (r[i] != o.r[i] && r[i] != UNKNOWN) { r[i] = UNKNOWN; ch = true; }
      if (!lost && (o.lost || o.stack.size() != stack.size())) { lost = true; stack.clear(); ch = true; }
      if (!lost) for (int i = 0; i < stack.size(); i++) if (!stack.get(i).equals(o.stack.get(i)) && stack.get(i) != UNKNOWN) { stack.set(i, UNKNOWN); ch = true; }
      return ch;
    }
    int pop() { return lost || stack.isEmpty() ? UNKNOWN : stack.remove(stack.size() - 1); }
  }
  final Program p; final Listing L; final int ds;
  final Map<Address, Integer> entry = new HashMap<>(), exit = new HashMap<>();
  final Map<Address, Set<Integer>> in = new HashMap<>();
  final Map<Address, Integer> at = new LinkedHashMap<>();
  final Map<Address, Integer> entryES = new HashMap<>(), exitES = new HashMap<>();
  /** segment of the memory operand(s) of each instruction: {read, write}; -1 not known, -3 ES as passed by the caller */
  final Map<Address, int[]> mem = new HashMap<>();
  int ss = UNKNOWN;
  int changed, ambiguous;
  boolean keeps(Function f, String reg) { if (f == null) return false; String c = f.getCallingConventionName(); return c != null && c.contains("keeps") && Arrays.asList(c.split("_")).contains(reg); }
  int[] segs(Instruction i, St s, int ds0, int es0) {
    int pre = -9;
    try { for (byte b : i.getBytes()) { int x = b & 0xff; if (x == 0x26) pre = ES; else if (x == 0x2e) pre = 100; else if (x == 0x36) pre = 101; else if (x == 0x3e) pre = DS; else if (x != 0xf2 && x != 0xf3 && x != 0xf0) break; } } catch (Exception e) { return null; }
    String m = i.getMnemonicString().split("\\.")[0];
    int d = pre;
    if (pre == -9) { d = DS; for (int k = 0; k < i.getNumOperands(); k++) for (Object o : i.getOpObjects(k)) if (o instanceof Register g && g.getName().equals("BP") && i.getDefaultOperandRepresentation(k).contains("[")) d = 101; }
    int v = d == 100 ? (int) ((SegmentedAddress) i.getAddress()).getSegment() : d == 101 ? ss : s.r[d];
    int e = s.r[ES];
    if (v == ENTRY) v = ds0; if (v == ENTRY_ES) v = es0 == UNKNOWN ? ENTRY_ES : es0; if (e == ENTRY) e = ds0; if (e == ENTRY_ES) e = es0 == UNKNOWN ? ENTRY_ES : es0;
    if (m.startsWith("STOS")) return new int[] {e, e};
    if (m.startsWith("MOVS")) return new int[] {v, e};
    if (m.startsWith("SCAS")) return new int[] {e, e};
    if (m.startsWith("CMPS")) return new int[] {v, v};
    return new int[] {v, v};
  }
  SegFlow(Program p, int ds) { this.p = p; L = p.getListing(); this.ds = ds; }

  /** Ghidra lists the operands of "MOV sreg,reg" (8E, register form) the wrong way round */
  static boolean swapped(Instruction i) { try { byte[] b = i.getBytes(); return (b[0] & 0xff) == 0x8e && (b[1] & 0xc0) == 0xc0; } catch (Exception e) { return false; } }
  int reg(Instruction i, int op) { if (swapped(i)) op = 1 - op; Register r = i.getRegister(op); return r == null ? -1 : R.indexOf(r.getName()); }
  /** full register written by an 8 or 16 bit register name */
  void kill(St s, Register r) {
    if (r == null) return;
    String n = r.getBaseRegister().getName(); if (n.length() > 2) n = n.substring(n.length() - 2);
    if (n.length() == 2 && "HL".indexOf(n.charAt(1)) >= 0) n = n.charAt(0) + "X";
    int k = R.indexOf(n); if (k >= 0) s.r[k] = UNKNOWN;
    k = R.indexOf(r.getName()); if (k >= 0) s.r[k] = UNKNOWN;
    if (r.getName().matches("[ABCD][HL]")) s.r[R.indexOf(r.getName().charAt(0) + "X")] = UNKNOWN;
  }
  void step(St s, Instruction i) {
    String m = i.getMnemonicString();
    int d = i.getNumOperands() > 0 ? reg(i, 0) : -1;
    if (m.equals("PUSH")) { if (!s.lost) { Scalar c = i.getScalar(0); s.stack.add(d >= 0 ? s.r[d] : i.getRegister(0) == null && c != null && OperandType.isScalar(i.getOperandType(0)) ? (int) c.getUnsignedValue() & 0xffff : UNKNOWN); } return; }
    if (m.equals("POP")) { int v = s.pop(); if (d >= 0) s.r[d] = v; return; }
    if (m.equals("PUSHF")) { if (!s.lost) s.stack.add(UNKNOWN); return; }
    if (m.equals("POPF")) { s.pop(); return; }
    if (m.equals("XCHG") && d >= 0 && reg(i, 1) >= 0) { int e = reg(i, 1), t = s.r[d]; s.r[d] = s.r[e]; s.r[e] = t; return; }
    int v = UNKNOWN;
    if (m.equals("MOV") && d >= 0) {
      int e = reg(i, 1);
      if (e >= 0) v = s.r[e];
      else if (i.getRegister(1) == null && OperandType.isScalar(i.getOperandType(1)) && i.getScalar(1) != null) v = (int) i.getScalar(1).getUnsignedValue() & 0xffff;
    }
    for (Object o : i.getResultObjects()) if (o instanceof Register r) {
      if (r.getName().equals("SP") && !m.startsWith("CALL") && !m.startsWith("RET") && !m.startsWith("INT")) { s.lost = true; s.stack.clear(); }
      kill(s, r);
    }
    if (d >= 0 && m.equals("MOV")) s.r[d] = v;
  }
  /** one pass over a function with symbolic entry DS; records call-site values */
  void function(Function f, Map<Address, Set<Integer>> callIn, Map<Address, Set<Integer>> callES, boolean record) {
    Address e = f.getEntryPoint();
    St s0 = new St(); s0.r[DS] = ENTRY; s0.r[ES] = ENTRY_ES;
    Map<Address, St> st = new HashMap<>(); st.put(e, s0);
    ArrayDeque<Address> q = new ArrayDeque<>(List.of(e));
    Integer out = null, outES = null; int guard = 0, here = entry.getOrDefault(e, ds), hereES = entryES.getOrDefault(e, UNKNOWN);
    while (!q.isEmpty() && guard++ < 60000) {
      Address a = q.poll(); Instruction i = L.getInstructionAt(a);
      if (i == null) continue;
      St s = st.get(a).copy();
      step(s, i);
      FlowType ft = i.getFlowType();
      List<Address> next = new ArrayList<>();
      if (ft.isCall()) {
        int keep = s.r[DS] = st.get(a).r[DS]; int v = keep;
        int[] was = st.get(a).r; int ve = was[ES];
        for (int k = 0; k < DS; k++) { boolean all = i.getFlows().length > 0; for (Address t : i.getFlows()) all &= keeps(p.getFunctionManager().getFunctionAt(t), R.get(k)); s.r[k] = all ? was[k] : UNKNOWN; }
        Integer re = null;
        for (Address t : i.getFlows()) { callES.computeIfAbsent(t, k -> new TreeSet<>()).add(ve == ENTRY_ES ? hereES : ve == ENTRY ? here : ve); int x = exitES.getOrDefault(t, UNKNOWN); if (x == ENTRY_ES) x = ve; if (x == ENTRY) x = keep; re = re == null || re == x ? x : UNKNOWN; }
        s.r[ES] = re == null ? UNKNOWN : re;
        for (Address t : i.getFlows()) { callIn.computeIfAbsent(t, k -> new TreeSet<>()).add(keep == ENTRY ? here : keep); int x = exit.getOrDefault(t, ENTRY); v = x == ENTRY ? keep : x; }
        s.r[DS] = v;
      } else if (ft.isTerminal() && i.getMnemonicString().startsWith("RET")) { out = out == null ? s.r[DS] : out == s.r[DS] ? out : UNKNOWN; outES = outES == null ? s.r[ES] : outES == s.r[ES] ? outES : UNKNOWN; }
      if (i.getMnemonicString().startsWith("INT")) { int ke = s.r[ES]; Arrays.fill(s.r, 0, DS, UNKNOWN); s.r[ES] = ke; }
      if (i.getFallThrough() != null) next.add(i.getFallThrough());
      if (!ft.isCall()) {
        for (Address t : i.getFlows()) next.add(t);
        for (Reference r : i.getReferencesFrom()) if (r.getReferenceType().isComputed() && r.getReferenceType().isJump()) next.add(r.getToAddress());
      }
      for (Address t : next) {
        if (!f.getBody().contains(t)) {
          Function g = p.getFunctionManager().getFunctionAt(t);
          if (g != null) { callES.computeIfAbsent(t, k -> new TreeSet<>()).add(s.r[ES] == ENTRY_ES ? hereES : s.r[ES] == ENTRY ? here : s.r[ES]); { int x = exitES.getOrDefault(t, UNKNOWN); if (x == ENTRY_ES) x = s.r[ES]; if (x == ENTRY) x = s.r[DS]; outES = outES == null || outES == x ? x : UNKNOWN; } callIn.computeIfAbsent(t, k -> new TreeSet<>()).add(s.r[DS] == ENTRY ? here : s.r[DS]); int x = exit.getOrDefault(t, ENTRY); int v = x == ENTRY ? s.r[DS] : x; out = out == null ? v : out == v ? out : UNKNOWN; }
          continue;
        }
        St o = st.get(t);
        if (o == null) { st.put(t, s.copy()); q.add(t); } else if (o.join(s)) q.add(t);
      }
    }
    exit.put(e, out == null ? ENTRY : out); exitES.put(e, outES == null ? UNKNOWN : outES);
    if (record) for (Map.Entry<Address, St> z : st.entrySet()) { Instruction i = L.getInstructionAt(z.getKey()); if (i != null) mem.put(z.getKey(), segs(i, z.getValue(), here, hereES)); }
    if (record) for (Map.Entry<Address, St> z : st.entrySet()) { int v = z.getValue().r[DS]; at.put(z.getKey(), v == ENTRY ? here : v); }
  }
  void run(java.util.function.Consumer<String> say) throws Exception {
    List<Function> fs = new ArrayList<>();
    for (Function f : p.getFunctionManager().getFunctions(true)) fs.add(f);
    for (int n = 0; n < 12; n++) {
      Map<Address, Set<Integer>> ci = new HashMap<>(), ce = new HashMap<>();
      for (Function f : fs) function(f, ci, ce, false);
      boolean same = true;
      for (Function f : fs) {
        Set<Integer> v = new TreeSet<>(ci.getOrDefault(f.getEntryPoint(), Set.of())); v.remove(UNKNOWN);
        int e = v.size() == 1 ? v.iterator().next() : ds;
        if (entry.getOrDefault(f.getEntryPoint(), ds) != e) same = false;
        entry.put(f.getEntryPoint(), e);
        in.put(f.getEntryPoint(), v);
        Set<Integer> w = ce.getOrDefault(f.getEntryPoint(), Set.of());
        int ee = w.size() == 1 ? w.iterator().next() : UNKNOWN; if (ee < 0) ee = UNKNOWN;
        if (entryES.getOrDefault(f.getEntryPoint(), UNKNOWN) != ee) same = false;
        entryES.put(f.getEntryPoint(), ee);
      }
      if (same && n > 2) break;
    }
    Map<Address, Set<Integer>> ci = new HashMap<>(), ce = new HashMap<>();
    for (Function f : fs) function(f, ci, ce, true);
    ProgramContext c = p.getProgramContext(); Register r = p.getRegister("DS");
    StringBuilder mixed = new StringBuilder(), other = new StringBuilder(), leak = new StringBuilder();
    for (Function f : fs) {
      Set<Integer> v = in.get(f.getEntryPoint());
      if (v.size() > 1) { mixed.append(' ').append(f.getName()); for (int x : v) mixed.append(':').append(Integer.toHexString(x)); }
      else if (entry.get(f.getEntryPoint()) != ds) other.append(' ').append(f.getName()).append(':').append(Integer.toHexString(entry.get(f.getEntryPoint())));
      if (exit.get(f.getEntryPoint()) != ENTRY && exit.get(f.getEntryPoint()) != UNKNOWN) leak.append(' ').append(f.getName()).append(':').append(Integer.toHexString(exit.get(f.getEntryPoint())));
    }
    for (Map.Entry<Address, Integer> z : at.entrySet()) {
      Instruction i = L.getInstructionAt(z.getKey()); int v = z.getValue();
      if (i == null) continue;
      if (v == UNKNOWN) ambiguous++; else if (v != ds) changed++;
      c.setValue(r, i.getMinAddress(), i.getMaxAddress(), BigInteger.valueOf(v == UNKNOWN ? ds : v));
    }
    int nes = 0; Register er = p.getRegister("ES");
    for (Function f : fs) { int v = entryES.get(f.getEntryPoint()); Address x = f.getEntryPoint(); if (v >= 0) { nes++; c.setValue(er, x, x, BigInteger.valueOf(v)); } else c.remove(x, x, er); }
    int kn = 0, un = 0, pe = 0; for (int[] v : mem.values()) if (v != null) { if (v[1] == UNKNOWN || v[0] == UNKNOWN) un++; else if (v[1] == ENTRY_ES || v[0] == ENTRY_ES) pe++; else kn++; }
    say.accept("ESFLOW entryES known for " + nes + " of " + fs.size() + " functions; operand segments known " + kn + " passed " + pe + " unknown " + un);
    say.accept("DSFLOW other=" + changed + " unknown=" + ambiguous + " entryDS{" + other + " } mixed{" + mixed + " } returnsDS{" + leak + " }");
  }
}
