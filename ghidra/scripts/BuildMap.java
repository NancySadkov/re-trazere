// Applies maps/<key>.{seeds,funcs,tables,volatile,names} to the current program.
// args: <mapsDir> <code|names>; per-program config in maps/programs.txt
// "code" runs before auto-analysis (flow, dispatch tables), "names" after it (symbols, types, comments).
import ghidra.app.script.GhidraScript;
import ghidra.app.cmd.disassemble.DisassembleCommand;
import ghidra.app.cmd.function.*;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.lang.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.pcode.*;
import ghidra.program.model.symbol.*;
import java.io.*;
import java.math.BigInteger;
import java.nio.file.*;
import java.util.*;

public class BuildMap extends GhidraScript {
  SegmentedAddressSpace sp;
  int cs, ds;

  List<String> lines(String f) throws Exception {
    File x = new File(f);
    List<String> r = new ArrayList<>();
    if (x.exists()) for (String l : Files.readAllLines(x.toPath())) if (!l.isBlank() && !l.startsWith("#")) r.add(l);
    return r;
  }
  Address at(int seg, int off) { return sp.getAddress(seg, off); }
  /** Same linear address, expressed in the segment of the containing memory block. */
  Address canon(int seg, int off) {
    Address a = at(seg, off);
    var b = getMemoryBlock(a);
    return b == null ? a : b.getStart().add(a.subtract(b.getStart()));
  }
  int hex(String s) { return Integer.parseInt(s, 16); }
  void dis(Address a) {
    if (getInstructionAt(a) == null) new DisassembleCommand(a, null, true).applyTo(currentProgram);
  }
  void fn(Address a) throws Exception {
    dis(a);
    if (isInnerLabel(a)) return;
    if (getInstructionAt(a) == null) { println("NOCODE " + a); return; }
    if (getFunctionAt(a) == null)
      new CreateFunctionCmd(null, a, null, SourceType.ANALYSIS, false, true).applyTo(currentProgram);
    if (getFunctionAt(a) == null) println("NOFUNC " + a);
  }

  public void run() throws Exception {
    String[] g = getScriptArgs(), q = null;
    for (String l : lines(g[0] + "/programs.txt")) if (l.startsWith(currentProgram.getName() + " ")) q = l.trim().split("\\s+");
    if (q == null) { println("no config"); return; }
    String b = g[0] + "/" + q[1];
    sp = (SegmentedAddressSpace) currentProgram.getAddressFactory().getDefaultAddressSpace();
    cs = hex(q[2]);
    ds = hex(q[4]);
    loadLabels(b);
    if (g[1].equals("code")) { code(b, hex(q[3])); demoteLabels(); } else { demoteLabels(); terminators(); tailCalls(); refreshBodies(); overrides(b); names(b); tailCalls(); refreshBodies(); overrides(b); boolean asm = q.length > 5 && q[5].equals("asm"); if (asm) asmConvention(g[0]); callOverrides(asm); stackSegment(b); if (asm) dataSegment(); }
  }

  // ---- dispatch tables. Lines: "site call|jump tab n" (table at DS), "site sparse tab n" (Borland
  // value list + target list in CS), "site jumpto t1 t2 ..." (computed jump with explicit targets)
  static class Tab { int site, tab; String kind; ArrayList<Integer> tg = new ArrayList<>(); int[] vals; }
  List<Tab> tables(String b) throws Exception {
    List<Tab> r = new ArrayList<>();
    for (String l : lines(b + ".tables")) {
      String[] t = l.trim().split("\\s+");
      Tab x = new Tab();
      x.site = hex(t[0]);
      x.kind = t[1];
      if (x.kind.equals("jumpto")) for (int i = 2; i < t.length; i++) x.tg.add(hex(t[i]));
      else {
        x.tab = hex(t[2]);
        int n = Integer.parseInt(t[3]);
        boolean s = x.kind.equals("sparse");
        if (s) x.vals = new int[n];
        for (int i = 0; i < n; i++) {
          if (s) x.vals[i] = getShort(at(cs, x.tab + 2 * i)) & 0xffff;
          x.tg.add(getShort(at(s ? cs : ds, x.tab + 2 * i + (s ? 2 * n : 0))) & 0xffff);
        }
      }
      r.add(x);
    }
    return r;
  }

  /** maps/KEY.ss: "seg" = the program's constant stack segment. Routines that address [BP+n] with a BP they did not derive
   *  from SP use it as a data segment; tell the decompiler so, or it shows those variables at DS. */
  final Map<String, String> convXml = new HashMap<>();
  /** DS at every instruction (SegFlow); functions that always return with one fixed DS say so in their convention */
  void dataSegment() throws Exception {
    SegFlow w = new SegFlow(currentProgram, ds);
    w.run(this::println);
    var se = new ghidra.program.database.SpecExtension(currentProgram);
    Set<String> made = new TreeSet<>();
    for (Map.Entry<Address, Integer> e : w.exit.entrySet()) {
      Function f = getFunctionAt(e.getKey());
      String c = f.getCallingConventionName(), x = convXml.get(c);
      if (e.getValue() < 0 || x == null) continue;
      String n = c + String.format("_sets_DS_%04x", e.getValue());
      // the name says everything about the convention; Ghidra throws when one with an injection is registered again
      if (made.add(n) && currentProgram.getCompilerSpec().getCallingConvention(n) == null) se.addReplaceCompilerSpecExtension(x.replace("\"" + c + "\"", "\"" + n + "\"").replace("<register name=\"DS\"/>", "")
          .replace("<input>", String.format("<pcode inject=\"uponreturn\"><body><![CDATA[ DS = 0x%x; ]]></body></pcode><input>", e.getValue())), monitor);
      f.setCallingConvention(n);
    }
    println("DSRETURN " + made.size() + " conventions");
  }

  void stackSegment(String b) throws Exception {
    List<String> l = lines(b + ".ss");
    if (l.isEmpty()) return;
    int n = 0;
    Register ss = currentProgram.getRegister("SS");
    for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
      boolean frame = false, bp = false;
      for (Instruction i : currentProgram.getListing().getInstructions(f.getBody(), true)) {
        String x = i.toString();
        if (x.startsWith("MOV BP,SP") || x.startsWith("SUB SP")) frame = true;
        if (x.contains("[BP")) bp = true;
      }
      AddressSetView body = f.getBody();
      for (AddressRange r : body) {
        if (bp && !frame) currentProgram.getProgramContext().setValue(ss, r.getMinAddress(), r.getMaxAddress(), BigInteger.valueOf(hex(l.get(0))));
        else currentProgram.getProgramContext().remove(r.getMinAddress(), r.getMaxAddress(), ss);
      }
      if (bp && !frame) n++;
    }
    println("STACKSEG " + n);
  }

  void code(String b, int end) throws Exception {
    registerIntConventions();
    currentProgram.getProgramContext().setValue(currentProgram.getRegister("DS"), at(cs, 0), at(cs, end - 1), BigInteger.valueOf(ds));
    if (getMemoryBlock(at(0, 0x4f0)) == null) {
      var mb = currentProgram.getMemory().createUninitializedBlock("LOWMEM", at(0, 0), 0x600, false);
      mb.setWrite(true);
      mb.setVolatile(true);
      mb.setComment("Real-mode IVT, BIOS data, and the 0000:04F0 inter-program communication area");
    }
    // uninitialised data past the end of the file image: "seg off len"
    for (String l : lines(b + ".bss")) {
      String[] t = l.trim().split("\\s+");
      Address a = at(hex(t[0]), hex(t[1]));
      if (getMemoryBlock(a) == null) currentProgram.getMemory().createUninitializedBlock("BSS", a, hex(t[2]), false).setWrite(true);
    }
    ReferenceManager rm = currentProgram.getReferenceManager();
    Set<Integer> jumpT = new HashSet<>();
    for (int pass = 0; pass < 2; pass++) { // twice: in a new project there is no stray code to clear until the first pass
    // data ranges that linear flow ran into (e.g. behind an INT 21h/4Ch exit): stop the flow, clear, re-seed
    for (String l : lines(b + ".data")) {
      String[] t = l.trim().split("\\s+");
      Address lo = at(cs, hex(t[0])), hi = at(cs, hex(t[1]));
      Instruction prev = getInstructionBefore(lo);
      if (prev != null && prev.getMnemonicString().equals("INT") && prev.getMaxAddress().next().equals(lo)) prev.setFallThrough(null);
      clearListing(lo, hi);
    }
      for (String l : lines(b + ".seeds")) dis(at(cs, hex(l.trim().split("\\s+")[0])));
      dis(at(cs, 0));
      terminateInts();
    }
    for (Tab x : tables(b)) {
      boolean call = x.kind.equals("call"), sparse = x.vals != null;
      Address s = at(cs, x.site);
      int n = x.tg.size();
      if (!x.kind.equals("jumpto")) {
        int seg = sparse ? cs : ds;
        for (int i = 0; i < n * (sparse ? 2 : 1); i++) {
          Address p = at(seg, x.tab + 2 * i);
          clearListing(p, p.add(1));
          createData(p, Undefined2DataType.dataType);
          int k = sparse ? i - n : i;
          if (k >= 0) rm.addMemoryReference(p, at(cs, x.tg.get(k)), RefType.DATA, SourceType.USER_DEFINED, 0);
        }
        createLabel(at(seg, x.tab), String.format(call ? "calltab_%04x" : sparse ? "switch_values_%04x" : "jmptab_%04x", x.tab), false, SourceType.ANALYSIS);
        if (sparse) createLabel(at(seg, x.tab + 2 * n), String.format("switch_targets_%04x", x.tab), false, SourceType.ANALYSIS);
      }
      dis(s);
      for (int t : x.tg) {
        dis(at(cs, t));
        rm.addMemoryReference(s, at(cs, t), call ? RefType.COMPUTED_CALL : RefType.COMPUTED_JUMP, SourceType.USER_DEFINED, 0);
        if (!call) jumpT.add(t);
      }
      if (sparse) {
        StringBuilder sb = new StringBuilder("Borland sparse switch (value list, then target list). Case index = value:");
        Map<Integer, String> cm = new LinkedHashMap<>();
        for (int k = 0; k < n; k++) {
          String v = x.vals[k] >= 0x20 && x.vals[k] < 0x7f ? "'" + (char) x.vals[k] + "'" : "0x" + Integer.toHexString(x.vals[k]);
          sb.append(" ").append(k).append("=").append(v);
          cm.merge(x.tg.get(k), "case " + v, (p, q) -> p + ", " + q.substring(5));
        }
        setPreComment(s, sb.toString());
        for (var e : cm.entrySet()) setPreComment(at(cs, e.getKey()), e.getValue());
      }
    }
    Set<Integer> want = new TreeSet<>();
    want.add(0);
    for (String l : lines(b + ".funcs")) want.add(hex(l.trim().split("\\s+")[0]));
    // a switch case is not a function unless something really calls it
    for (int f : jumpT) {
      boolean called = false;
      for (Reference r : getReferencesTo(at(cs, f))) if (r.getReferenceType().isCall()) called = true;
      if (!called) {
        want.remove(f);
        if (getFunctionAt(at(cs, f)) != null) removeFunctionAt(at(cs, f));
      }
    }
    for (int f : want) fn(at(cs, f));
    adopt(b);
    demoteLabels(); overrides(b);
  }

  /** Adds switch-case code (computed-jump targets and whatever they flow to) to the dispatching function. */
  void adopt(String b) throws Exception {
    for (Tab x : tables(b)) {
      if (x.kind.equals("call")) continue;
      Function f = getFunctionContaining(at(cs, x.site));
      if (f == null) { println("NOFUNC table " + Integer.toHexString(x.site)); continue; }
      AddressSet body = new AddressSet(f.getBody());
      Deque<Address> w = new ArrayDeque<>();
      for (int t : x.tg) w.push(at(cs, t));
      while (!w.isEmpty()) {
        Address p = w.pop();
        Instruction in = getInstructionAt(p);
        if (in == null || body.contains(p) || getFunctionContaining(p) != null) continue;
        body.add(in.getMinAddress(), in.getMaxAddress());
        if (in.getFallThrough() != null) w.push(in.getFallThrough());
        if (!in.getFlowType().isCall()) for (Address q : in.getFlows()) w.push(q);
      }
      f.setBody(body);
    }
  }

  /** JMP to the entry of another function = call + return. Ghidra only marks those it finds itself during auto-analysis. */
  void tailCalls() throws Exception {
    int n = 0;
    for (Instruction i : currentProgram.getListing().getInstructions(true)) {
      if (!i.getMnemonicString().startsWith("JMP") || i.getFlowOverride() != FlowOverride.NONE || i.getFlows().length != 1) continue;
      Address t = i.getFlows()[0]; Function g = getFunctionAt(t), f = getFunctionContaining(i.getAddress());
      if (g == null || f == null || f.getEntryPoint().equals(t)) continue;
      i.setFlowOverride(FlowOverride.CALL_RETURN); n++;
    }
    println("TAILCALL " + n);
  }

  /** The decompiler reads overrides per function: every function whose flow reaches a dispatch site needs one. */
  void overrides(String b) throws Exception {
    Map<Address, Tab> sites = new HashMap<>();
    for (Tab x : tables(b)) if (!x.kind.equals("call")) sites.put(at(cs, x.site), x);
    if (sites.isEmpty()) return;
    StringBuilder who = new StringBuilder();
    // an override left on a function that no longer reaches the jump crashes the decompiler
    List<Symbol> stale = new ArrayList<>();
    for (Symbol y : currentProgram.getSymbolTable().getAllSymbols(false)) if (y.getParentNamespace().getName().startsWith("jmp_")) stale.add(y);
    for (Symbol y : stale) y.delete();
    int n = 0;
    for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
      Set<Address> seen = new HashSet<>();
      Deque<Address> w = new ArrayDeque<>();
      w.push(f.getEntryPoint());
      while (!w.isEmpty()) {
        Address p = w.pop();
        if (!seen.add(p)) continue;
        Instruction in = getInstructionAt(p);
        if (in == null) continue;
        Tab x = sites.get(p);
        if (x != null) {
          // same symbols JumpTable.writeOverride makes, minus its "site must be in the body" check
          SymbolTable st = currentProgram.getSymbolTable();
          Namespace ns = HighFunction.findCreateNamespace(st, HighFunction.findCreateOverrideSpace(f), "jmp_" + p);
          HighFunction.clearNamespace(st, ns); who.append(" ").append(f.getEntryPoint()).append(">").append(p);
          HighFunction.createLabelSymbol(st, p, "switch", ns, SourceType.USER_DEFINED, false);
          for (int i = 0; i < x.tg.size(); i++)
            HighFunction.createLabelSymbol(st, at(cs, x.tg.get(i)), "case_" + i, ns, SourceType.USER_DEFINED, false);
          n++;
        }
        if (in.getFallThrough() != null) w.push(in.getFallThrough());
        if (!in.getFlowType().isCall()) for (Address q : in.getFlows()) w.push(q);
      }
    }
    println("OVERRIDES " + n + who);
  }

  /** Registers (besides AX) read by a DOS/BIOS service; "BCD" when unknown. */
  static String intRegs(int n, int ah) {
    if (n == 0x21) switch (ah) {
      case 0x19: case 0x2a: case 0x2c: case 0x30: case 0x35: case 0x49: case 0x4c: case 0x4d: case 0x4f: case 0x51: case 0x59: case 0x62: case 0x2f: case 0x54: case 0x0b: case 0x07: case 0x08: case 0x01: return "";
      case 0x02: case 0x09: case 0x0a: case 0x0e: case 0x1a: case 0x25: case 0x31: case 0x33: case 0x36: case 0x39: case 0x3a: case 0x3b: case 0x3d: case 0x41: case 0x47: case 0x56: return "D";
      case 0x3e: case 0x45: case 0x48: case 0x4a: case 0x50: case 0x58: return "B";
      case 0x3c: case 0x43: case 0x4e: case 0x5b: return "CD";
      case 0x4b: return "BD";
      case 0x46: return "BC";
    }
    if (n == 0x10) switch (ah) { case 0: case 0x0f: return ""; case 0x0b: case 0x12: case 0x1a: return "B"; }
    if (n == 0x11 || n == 0x12 || n == 0x15 || n == 0x16) return "";
    if (n == 0x33 && (ah == 0)) return "";
    if (n == 0x1a && ah == 0) return "";
    return "BCD";
  }
  int constAH(Instruction in) {
    for (int k = 0; k < 14; k++) {
      if (k > 0 && !in.getFlowType().isFallthrough()) return -1;
      Instruction pr = in.getPrevious();
      if (pr == null || !in.getMinAddress().equals(pr.getMaxAddress().next())) return -1;
      in = pr;
      Register r = in.getNumOperands() > 0 ? in.getRegister(0) : null;
      if (r == null || !(r.getName().equals("AH") || r.getName().equals("AX")) || in.getMnemonicString().equals("PUSH")) continue;
      if (in.getMnemonicString().equals("XOR") && r.equals(in.getRegister(1))) return 0;
      if (!in.getMnemonicString().equals("MOV") || in.getScalar(1) == null) return -1;
      int v = (int) in.getScalar(1).getUnsignedValue();
      return r.getName().equals("AH") ? v & 0xff : v >> 8 & 0xff;
    }
    return -1;
  }
  /** Ghidra calls every INT / indirect CALL with the default C model, which claims BX/CX/DX/ES and the flags survive, so
   *  carry-flag error tests read the wrong value. Give each site a prototype override with the real register effects.
   *  Overrides are per function, so follow the flow the decompiler follows (shared tails included). */
  void callOverrides(boolean asm) throws Exception {
    int ni = 0, nc = 0;
    SymbolTable st = currentProgram.getSymbolTable();
    List<Symbol> old = new ArrayList<>();
    for (Symbol y : st.getAllSymbols(false)) if (y.getName().startsWith("prt_") && y.getParentNamespace().getName().equals("override")) old.add(y);
    for (Symbol y : old) y.delete();
    for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
      ArrayDeque<Address> q = new ArrayDeque<>(List.of(f.getEntryPoint()));
      Set<Address> seen = new HashSet<>();
      while (!q.isEmpty()) {
        Address a = q.poll();
        Instruction in = getInstructionAt(a);
        if (in == null || !seen.add(a)) continue;
        if (in.getFallThrough() != null) q.add(in.getFallThrough());
        FlowType ft = in.getFlowType();
        if (ft.isJump()) for (Address t : in.getFlows()) if (getFunctionAt(t) == null) q.add(t);
        if (ft.isJump() && ft.isComputed()) for (Reference r : in.getReferencesFrom()) if (r.getReferenceType().isJump()) q.add(r.getToAddress());
        String conv;
        FunctionDefinitionDataType d = new FunctionDefinitionDataType(CategoryPath.ROOT, "swi", currentProgram.getDataTypeManager());
        if (in.getMnemonicString().equals("INT")) {
          int n = (int) in.getScalar(0).getUnsignedValue();
          String regs = "A" + intRegs(n, constAH(in));
          conv = "__int_" + regs;
          ParameterDefinition[] pd = new ParameterDefinition[regs.length()];
          for (int k = 0; k < pd.length; k++) pd[k] = new ParameterDefinitionImpl(regs.toLowerCase().charAt(k) + "x", WordDataType.dataType, null);
          d.setName(String.format("int%02x_%s", n, regs));
          d.setArguments(pd);
          d.setReturnType(WordDataType.dataType);
          ni++;
        } else if (asm && ft.isCall() && ft.isComputed()) {
          conv = "__asm16";
          d.setName("asm_indirect");
          d.setVarArgs(true);
          d.setReturnType(Undefined2DataType.dataType);
          nc++;
        } else continue;
        d.setCallingConvention(conv);
        // not HighFunctionDBUtil.writeOverride: it clears the entries of other functions that share this tail
        new DataTypeSymbol(d, "prt", HighFunctionDBUtil.AUTO_CAT).writeSymbol(st, a, HighFunction.findCreateOverrideSpace(f), currentProgram.getDataTypeManager(), false);
      }
    }
    println("CALLOVR int=" + ni + " indirect=" + nc);
  }

  /** Must run before analysis: the data type manager caches the list of known conventions. */
  void registerIntConventions() throws Exception {
    var se = new ghidra.program.database.SpecExtension(currentProgram);
    for (String regs : "A AB AD ACD ABD ABC ABCD".split(" ")) {
      String conv = "__int_" + regs;
      if (currentProgram.getCompilerSpec().getCallingConvention(conv) != null) continue;
      StringBuilder x = new StringBuilder("<prototype name=\"" + conv + "\" extrapop=\"0\" stackshift=\"0\" strategy=\"register\"><input>");
      for (char c : regs.toCharArray()) x.append("<pentry minsize=\"1\" maxsize=\"2\"><register name=\"" + c + "X\"/></pentry>");
      x.append("</input><output><pentry minsize=\"1\" maxsize=\"2\"><register name=\"AX\"/></pentry></output><unaffected>");
      for (String r : "SP BP SI DI CS DS SS DF".split(" ")) x.append("<register name=\"" + r + "\"/>");
      x.append("</unaffected><killedbycall>");
      for (String r : "BX CX DX ES CF PF AF ZF SF OF".split(" ")) x.append("<register name=\"" + r + "\"/>");
      se.addReplaceCompilerSpecExtension(x.append("</killedbycall></prototype>").toString(), monitor);
    }
  }

  /** Addresses the name files declare as labels ("l") and that nothing CALLs are parts of a function. Analysis promotes some of
   *  them to functions (shared-return heuristic) and turns the jumps to them into calls; undo that so every build is identical. */
  boolean isInnerLabel(Address a) throws Exception {
    if (!labels.contains(a)) return false;
    for (Reference r : getReferencesTo(a)) {
      Instruction i = getInstructionAt(r.getFromAddress());
      if (i != null && i.getMnemonicString().startsWith("CALL")) return false;
    }
    return true;
  }
  void demoteLabels() throws Exception {
    int n = 0;
    for (Address a : labels) {
      if (!isInnerLabel(a)) continue;
      if (getFunctionAt(a) != null) { removeFunctionAt(a); n++; }
      for (Reference r : getReferencesTo(a)) {
        Instruction i = getInstructionAt(r.getFromAddress());
        if (i != null && i.getFlowOverride() != FlowOverride.NONE) i.setFlowOverride(FlowOverride.NONE);
      }
    }
    if (n > 0) println("DEMOTED " + n);
  }
  Set<Address> labels = new TreeSet<>();
  void loadLabels(String b) throws Exception {
    List<String> all = lines(b + ".names");
    File[] ps = new File(new File(b).getParentFile(), "parts").listFiles();
    String key = new File(b).getName();
    if (ps != null) for (File f : ps) if (f.getName().matches(key + "(_\\w+)?\\.names")) all.addAll(lines(f.getPath()));
    for (String l : all) {
      String[] t = l.split("\t", -1);
      if (!t[0].equals("l")) continue;
      String[] o = t[1].split(":");
      if (o.length == 1 || hex(o[0]) == cs) labels.add(at(cs, hex(o[o.length - 1])));
    }
  }

  /** Bodies computed before a later clear/re-seed go stale; recompute them from the final code. */
  /** INT 21h AH=4Ch ends the program; without telling Ghidra the bytes behind it decompile as garbage. Functions that can only end
   *  that way are marked as not returning. */
  void terminateInts() throws Exception {
    for (Instruction i : currentProgram.getListing().getInstructions(true))
      if (i.getMnemonicString().equals("INT") && (i.getScalar(0).getUnsignedValue() & 0xff) == 0x21 && constAH(i) == 0x4c) i.setFlowOverride(FlowOverride.CALL_RETURN);
  }
  void terminators() throws Exception {
    terminateInts();
    StringBuilder who = new StringBuilder();
    for (boolean more = true; more; ) {
      more = false;
      for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
        if (f.hasNoReturn()) continue;
        Set<Address> seen = new HashSet<>();
        Deque<Address> w = new ArrayDeque<>(List.of(f.getEntryPoint()));
        boolean ret = false, end = false;
        while (!w.isEmpty() && !ret) {
          Address p = w.pop();
          Instruction in = getInstructionAt(p);
          if (in == null) { ret = true; break; }
          if (!seen.add(p)) continue;
          String m = in.getMnemonicString();
          if (m.startsWith("RET") || m.startsWith("IRET") || (m.equals("JMP") || m.equals("JMPF")) && in.getFlowType().isComputed()) { ret = true; break; }
          if (m.equals("INT") && in.getFlowOverride() == FlowOverride.CALL_RETURN) { end = true; continue; }
          boolean call = m.startsWith("CALL");
          if (call && in.getFlows().length == 1) { Function g = getFunctionAt(in.getFlows()[0]); if (g != null && g.hasNoReturn()) { end = true; continue; } }
          Address ft = in.getFlowOverride() == FlowOverride.CALL_RETURN && call ? in.getMaxAddress().next() : in.getFallThrough();
          if (ft != null) w.push(ft);
          if (!call) for (Address q : in.getFlows()) w.push(q);
        }
        if (!ret && end) { f.setNoReturn(true); who.append(" ").append(f.getName()); more = true; }
      }
    }
    for (Function f : currentProgram.getFunctionManager().getFunctions(true)) if (f.hasNoReturn())
      for (Reference r : getReferencesTo(f.getEntryPoint())) { Instruction i = getInstructionAt(r.getFromAddress()); if (i != null && i.getMnemonicString().startsWith("CALL")) i.setFlowOverride(FlowOverride.CALL_RETURN); }
    println("NORETURN" + who);
  }
  void refreshBodies() throws Exception {
    int n = 0;
    for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
      long before = f.getBody().getNumAddresses();
      CreateFunctionCmd.fixupFunctionBody(currentProgram, f, monitor);
      if (f.getBody().getNumAddresses() != before) { println("REBODY " + f.getEntryPoint() + " " + before + "->" + f.getBody().getNumAddresses()); n++; }
    }
    println("REBODY total " + n);
  }

  /** Hand-written code passes and returns values in any register, and the stock 16-bit models are wrong about what survives a
   *  call. Work out per function which registers it really preserves (following pushes, pops, moves and callees to a fixpoint)
   *  and give it a convention with exactly that list. Functions with a C stack frame keep the stock model. */
  static final String[] UNIT = "AL AH BL BH CL CH DL DH SI DI BP DS ES".split(" ");
  static final int U = UNIT.length, TOP = -1;
  Map<Address, boolean[]> keeps = new HashMap<>();
  static class St { int[] r; ArrayList<int[]> k; St(int[] r, List<int[]> k) { this.r = r; this.k = new ArrayList<>(k); } }
  static int[] units(Register r) {
    if (r == null) return new int[0];
    String n = r.getName();
    for (int i = 0; i < U; i++) if (UNIT[i].equals(n)) return new int[]{i};
    if (n.matches("E?[ABCD]X")) { int b = "ABCD".indexOf(n.charAt(n.length() - 2)); return new int[]{b * 2, b * 2 + 1}; }
    return new int[0];
  }
  boolean[] trace(Address entry) {
    boolean[] keep = new boolean[U];
    Arrays.fill(keep, true);
    Map<Address, St> in = new HashMap<>();
    ArrayDeque<Address> w = new ArrayDeque<>();
    int[] r0 = new int[U];
    for (int i = 0; i < U; i++) r0[i] = i;
    in.put(entry, new St(r0, List.of()));
    w.add(entry);
    int guard = 0;
    while (!w.isEmpty()) {
      if (++guard > 60000) return new boolean[U];
      Address a = w.poll();
      Instruction x = getInstructionAt(a);
      if (x == null) continue;
      St s = in.get(a);
      int[] r = s.r.clone();
      ArrayList<int[]> k = new ArrayList<>(s.k);
      String m = x.getMnemonicString();
      FlowType ft = x.getFlowType();
      int[] d = x.getNumOperands() > 0 ? units(x.getRegister(0)) : new int[0], e = x.getNumOperands() > 1 ? units(x.getRegister(1)) : new int[0];
      boolean spOp = x.getNumOperands() > 0 && x.getRegister(0) != null && x.getRegister(0).getName().equals("SP");
      if (m.equals("PUSH")) k.add(val(r, d));
      else if (m.equals("PUSHF")) k.add(new int[]{TOP, TOP});
      else if (m.equals("POP") || m.equals("POPF")) {
        int[] v = k.isEmpty() ? new int[]{TOP, TOP} : k.remove(k.size() - 1);
        if (m.equals("POP")) set(r, d, v);
      } else if (spOp && (m.equals("ADD") || m.equals("SUB")) && x.getScalar(1) != null) {
        int n = (int) x.getScalar(1).getSignedValue() / 2;
        if (m.equals("SUB")) n = -n;
        for (; n > 0 && !k.isEmpty(); n--) k.remove(k.size() - 1);
        for (; n < 0; n++) k.add(new int[]{TOP, TOP});
      } else if (spOp || m.equals("LEAVE")) return new boolean[U];
      else if (m.equals("MOV") && d.length > 0 && e.length > 0) set(r, d, val(r, e));
      else if (m.equals("XCHG") && d.length > 0 && e.length > 0) { int[] v = val(r, d).clone(), z = val(r, e).clone(); set(r, d, z); set(r, e, v); }
      else if (ft.isCall()) {
        boolean[] kp = null;
        if (!m.startsWith("INT")) for (Address t : x.getFlows()) { boolean[] q = keeps.get(t); if (q != null) { kp = kp == null ? q.clone() : kp; for (int i = 0; i < U; i++) kp[i] &= q[i]; } }
        if (m.equals("INT")) { kp = new boolean[U]; for (int i = 8; i < 12; i++) kp[i] = true; }
        for (int i = 0; i < U; i++) if ((kp == null || !kp[i]) && !(i == 11)) r[i] = TOP;
      } else {
        for (Object o : x.getResultObjects()) if (o instanceof Register q) for (int u : units(q)) r[u] = TOP;
        if (x.toString().contains(".REP") || m.contains("LOOP")) { r[4] = TOP; r[5] = TOP; }
      }
      if (ft.isTerminal() && !ft.isCall()) {
        if (m.startsWith("RET") || m.startsWith("IRET")) for (int i = 0; i < U; i++) keep[i] &= r[i] == i;
        continue;
      }
      List<Address> nx = new ArrayList<>();
      if (x.getFallThrough() != null) nx.add(x.getFallThrough());
      if (ft.isJump()) { nx.addAll(Arrays.asList(x.getFlows())); if (ft.isComputed()) for (Reference q : x.getReferencesFrom()) if (q.getReferenceType().isJump()) nx.add(q.getToAddress()); }
      if (ft.isJump() && ft.isComputed() && nx.isEmpty()) Arrays.fill(keep, false);
      for (Address t : nx) {
        St o = in.get(t);
        if (o == null) { in.put(t, new St(r.clone(), k)); w.add(t); continue; }
        boolean ch = false;
        for (int i = 0; i < U; i++) if (o.r[i] != r[i] && o.r[i] != TOP) { o.r[i] = TOP; ch = true; }
        int n = Math.min(o.k.size(), k.size());
        while (o.k.size() > n) { o.k.remove(0); ch = true; }
        for (int i = 0; i < n; i++) {
          int[] p = o.k.get(o.k.size() - 1 - i), z = k.get(k.size() - 1 - i);
          for (int j = 0; j < 2; j++) if (p[j] != z[j] && p[j] != TOP) { p = p.clone(); p[j] = TOP; o.k.set(o.k.size() - 1 - i, p); ch = true; }
        }
        if (ch) w.add(t);
      }
    }
    return keep;
  }
  static int[] val(int[] r, int[] u) { return u.length == 0 ? new int[]{TOP, TOP} : u.length == 1 ? new int[]{r[u[0]], u[0] >= 8 ? r[u[0]] : TOP} : new int[]{r[u[0]], r[u[1]]}; }
  static void set(int[] r, int[] u, int[] v) {
    if (u.length == 1) r[u[0]] = u[0] >= 8 ? (v[0] == v[1] ? v[0] : TOP) : v[0];
    else if (u.length == 2) { r[u[0]] = v[0]; r[u[1]] = v[1]; }
  }
  void asmConvention(String dir) throws Exception {
    // "MOV DL,64h / JMP random_below" is an entry point with its own arguments, not a thunk
    for (Function f : currentProgram.getFunctionManager().getFunctions(true)) if (f.isThunk()) f.setThunkedFunction(null);
    // an unknown stack purge makes the decompiler guess stack depths (and crash on the largest function); read it off the RETs
    for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
      int n = 0;
      for (Instruction i : currentProgram.getListing().getInstructions(f.getBody(), true)) if (i.getMnemonicString().startsWith("RET") && i.getNumOperands() > 0 && i.getScalar(0) != null) n = (int) i.getScalar(0).getUnsignedValue();
      f.setStackPurgeSize(n);
    }
    List<Function> fs = new ArrayList<>();
    for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
      byte[] h = getBytes(f.getEntryPoint(), 3);
      if (h[0] == 0x55 && (h[1] & 0xff) == 0x8b && (h[2] & 0xff) == 0xec) { boolean[] c = new boolean[U]; for (int i = 8; i < 12; i++) c[i] = true; keeps.put(f.getEntryPoint(), c); continue; }
      boolean[] all = new boolean[U];
      Arrays.fill(all, true);
      keeps.put(f.getEntryPoint(), all);
      fs.add(f);
    }
    for (boolean ch = true; ch; ) {
      ch = false;
      for (Function f : fs) { boolean[] k = trace(f.getEntryPoint()); if (!Arrays.equals(k, keeps.get(f.getEntryPoint()))) { boolean[] o = keeps.get(f.getEntryPoint()); for (int i = 0; i < U; i++) k[i] &= o[i]; if (!Arrays.equals(k, o)) { keeps.put(f.getEntryPoint(), k); ch = true; } } }
    }
    // Ghidra allows about 127 conventions per program: rarely used sets lose their half registers, then BP/ES
    for (int lim = 0; ; lim++) {
      Map<String, Integer> cnt = new HashMap<>();
      for (Function f : fs) cnt.merge(Arrays.toString(keeps.get(f.getEntryPoint())), 1, Integer::sum);
      if (cnt.size() <= 90) break;
      for (Function f : fs) {
        boolean[] k = keeps.get(f.getEntryPoint());
        if (cnt.get(Arrays.toString(k)) > 1 + lim / 2) continue;
        if (lim % 2 == 0) for (int i = 0; i < 8; i += 2) k[i] = k[i + 1] = k[i] && k[i + 1]; else k[10] = k[12] = false;
      }
    }
    String base = Files.readString(Paths.get(dir + "/asm16.xml"));
    var se = new ghidra.program.database.SpecExtension(currentProgram);
    se.addReplaceCompilerSpecExtension(base, monitor);
    convXml.put("__asm16", base);
    Set<String> made = new TreeSet<>();
    StringBuilder ds = new StringBuilder();
    for (Function f : fs) {
      boolean[] k = keeps.get(f.getEntryPoint());
      StringBuilder nm = new StringBuilder(), un = new StringBuilder();
      for (int i = 0; i < U; i++) {
        if (i == 11) continue;
        if (i < 8 && i % 2 == 0 && k[i] && k[i + 1]) { nm.append("_" + UNIT[i].charAt(0) + "X"); un.append("<register name=\"" + UNIT[i].charAt(0) + "X\"/>"); i++; continue; }
        if (k[i]) { nm.append("_" + UNIT[i]); un.append("<register name=\"" + UNIT[i] + "\"/>"); }
      }
      if (!k[11]) ds.append(" " + f.getName());
      String conv = nm.length() == 0 ? "__asm16" : "__asm16_keeps" + nm;
      String xml = base.replace("\"__asm16\"", "\"" + conv + "\"").replace("<unaffected>", "<unaffected>" + un);
      convXml.put(conv, xml);
      if (nm.length() > 0 && made.add(conv)) se.addReplaceCompilerSpecExtension(xml, monitor);
      f.setCallingConvention(conv);
    }
    println("ASMCONV " + fs.size() + " functions, " + made.size() + " preserve-sets");
    if (ds.length() > 0) println("DSCHANGED" + ds);
  }

  /** Variables changed by interrupt handlers: without this the decompiler folds polling loops away. */
  void vol(String b) throws Exception {
    int n = 0;
    for (String l : lines(b + ".volatile")) {
      String[] t = l.trim().split("\\s+");
      Address p = at(cs, hex(t[0]));
      DataType d = type(t[1]);
      Data x = getDataAt(p);
      if (x == null || !x.isDefined() || x.getLength() != d.getLength()) {
        clearListing(p, p.add(d.getLength() - 1));
        x = createData(p, d);
      }
      MutabilitySettingsDefinition.DEF.setChoice(x, MutabilitySettingsDefinition.VOLATILE);
      n++;
    }
    println("VOLATILE " + n);
  }

  DataType type(String t) throws Exception {
    if (t.isEmpty() || t.equals("-")) return null;
    int n = 0, i = t.lastIndexOf('[');
    if (i > 0 && t.indexOf('[') < i) {       // a[2][3]: 2 times a[3]
      int f = t.indexOf('['), e = t.indexOf(']');
      DataType row = type(t.substring(0, f) + t.substring(e + 1));
      return row == null ? null : new ArrayDataType(row, Integer.decode(t.substring(f + 1, e)), row.getLength());
    }
    if (i > 0) { n = Integer.decode(t.substring(i + 1, t.length() - 1)); t = t.substring(0, i); }
    DataType d;
    t = t.trim();
    if (t.endsWith("*")) {
      String base = t.substring(0, t.length() - 1).trim();
      boolean far = base.endsWith(" far");
      if (far) base = base.substring(0, base.length() - 4).trim();
      DataType q = base.equals("void") ? VoidDataType.dataType : type(base);
      if (q == null) return null;
      d = new PointerDataType(q, far ? 4 : 2, currentProgram.getDataTypeManager());
      return n > 0 ? new ArrayDataType(d, n, d.getLength()) : d;
    }
    switch (t) {
      case "void": return VoidDataType.dataType;
      case "bool": d = BooleanDataType.dataType; break;
      case "byte": d = ByteDataType.dataType; break;
      case "sbyte": d = SignedByteDataType.dataType; break;
      case "char": d = CharDataType.dataType; break;
      case "word": d = WordDataType.dataType; break;
      case "uint": d = UnsignedShortDataType.dataType; break;
      case "int": d = ShortDataType.dataType; break;
      case "ulong": d = UnsignedLongDataType.dataType; break;
      case "long": d = LongDataType.dataType; break;
      case "code": d = Undefined2DataType.dataType; break;
      case "b": d = ByteDataType.dataType; break;
      case "w": d = WordDataType.dataType; break;
      case "d": d = DWordDataType.dataType; break;
      case "sb": d = SignedByteDataType.dataType; break;
      case "sw": d = ShortDataType.dataType; break;
      case "c": d = CharDataType.dataType; break;
      case "fp": d = Pointer32DataType.dataType; break;
      case "cp": d = Undefined2DataType.dataType; break;
      default: d = currentProgram.getDataTypeManager().getDataType("/" + t); if (d == null) println("NOTYPE " + t);
    }
    return n > 0 && d != null ? new ArrayDataType(d, n, d.getLength()) : d;
  }

  // names file: kind<TAB>[seg:]off<TAB>name<TAB>type<TAB>comment
  // kinds: f function, l label, d data, s structure ("off" = size, fields in comment: "| +0d b name note")
  void names(String b) throws Exception {
    types(b);
    adopt(b);
    int nf = 0, nd = 0, nl = 0;
    SymbolTable st = currentProgram.getSymbolTable();
    List<String> all = lines(b + ".names");
    File[] ps = new File(new File(b).getParentFile(), "parts").listFiles();
    String key = new File(b).getName();
    if (ps != null) { Arrays.sort(ps); for (File p : ps) if (p.getName().matches(key + "(_\\w+)?\\.names")) all.addAll(lines(p.getPath())); }
    for (String l : all) {
      String[] t = l.split("\t", -1);
      String ty = t.length > 3 ? t[3].trim() : "", cm = t.length > 4 ? t[4].trim() : "";
      try {
        if (t[0].equals("s")) { struct(t[2], Integer.decode(t[1]), cm); continue; }
        int seg = t[0].equals("d") ? ds : cs;
        String o = t[1];
        if (o.contains(":")) { seg = hex(o.split(":")[0]); o = o.split(":")[1]; }
        Address p = canon(seg, hex(o));
        if (t[0].equals("f")) {
          Function f = getFunctionAt(p);
          if (f == null) { fn(p); f = getFunctionAt(p); }
          if (f == null) { println("MISSFN " + l); continue; }
          f.setName(t[2], SourceType.USER_DEFINED);
          if (!cm.isEmpty()) f.setComment(cm);
          nf++;
          continue;
        }
        if (t[0].equals("d")) {
          DataType d = type(ty);
          if (d != null) {
            for (int i = 0; i < d.getLength(); i++) if (getInstructionContaining(p.add(i)) != null) { if (p.subtract(at(cs, 0)) < 0x10000 && getFunctionContaining(p.add(i)) != null) throw new Exception("overlaps code"); clearListing(p.add(i)); }
            clearListing(p, p.add(d.getLength() - 1));
            createData(p, d);
          }
          if (!cm.isEmpty()) setEOLComment(p, cm);
          nd++;
        } else {
          if (!cm.isEmpty()) setPreComment(p, cm);
          nl++;
        }
        for (Symbol s : st.getSymbols(p))
          if (s.getSymbolType() == SymbolType.LABEL && !s.getName().equals(t[2]) && s.getParentNamespace().isGlobal() && s.getSource() != SourceType.USER_DEFINED) s.delete();
        createLabel(p, t[2], true, SourceType.USER_DEFINED);
      } catch (Exception e) { println("ERR " + l + " :: " + e); }
    }
    vol(b);
    println("NAMES funcs=" + nf + " data=" + nd + " labels=" + nl);
  }

  /** maps/types/COMMON.types and KEY*.types: "s size name - fields" structures, "enum name size - comment" followed by
   *  "c CONST value comment" lines. Structures may point at each other, so create them all before filling them. */
  Map<String, Long> consts = new LinkedHashMap<>();
  void types(String b) throws Exception {
    String key = new File(b).getName();
    File[] ps = new File(new File(b).getParentFile(), "types").listFiles();
    if (ps == null) return;
    Arrays.sort(ps);
    List<String> all = new ArrayList<>();
    for (File p : ps) if (p.getName().matches("(COMMON|" + key + ")(_\\w+)?\\.types")) { all.addAll(lines(p.getPath())); all.add("end"); } // "end" closes the last enum of the file
    DataTypeManager dm = currentProgram.getDataTypeManager();
    EnumDataType en = null;
    for (String l : all) {
      String[] t = l.split("\t", -1);
      if (en != null && !t[0].equals("c")) { dm.addDataType(en, DataTypeConflictHandler.REPLACE_HANDLER); en = null; }
      if (t[0].equals("enum")) { en = new EnumDataType(t[1], Integer.decode(t[2])); if (t.length > 4) en.setDescription(t[4]); }
      if (t[0].equals("c")) {
        long v = Long.decode(t[2]);
        Long o = consts.put(t[1], v);
        if (o != null && o != v) println("ERR const " + t[1] + " redefined");
        if (en != null) try { en.add(t[1], v, t.length > 3 ? t[3] : ""); } catch (Exception e) { println("ERR const " + l + " :: " + e.getMessage()); }
      }
      if (t[0].equals("t")) { DataType d = type(t[2]); if (d == null) println("ERR typedef " + l); else dm.addDataType(new TypedefDataType(t[1], d), DataTypeConflictHandler.REPLACE_HANDLER); }
      if (t[0].equals("u")) {
        UnionDataType un = new UnionDataType(t[1]);
        for (String m : t[3].split("\\|")) { String[] q = m.trim().split("\\s+"); DataType d = type(q[0].replace("~", " ")); if (d == null) println("ERR union " + l); else un.add(d, q[1], ""); }
        DataType o = dm.getDataType("/" + t[1]);
        if (o instanceof Union z) z.replaceWith(un); else dm.addDataType(un, DataTypeConflictHandler.REPLACE_HANDLER);
      }
      if (t[0].equals("s")) { DataType o = dm.getDataType("/" + t[2]); if (o == null) dm.addDataType(new StructureDataType(t[2], Integer.decode(t[1])), DataTypeConflictHandler.REPLACE_HANDLER); }
    }
    if (en != null) dm.addDataType(en, DataTypeConflictHandler.REPLACE_HANDLER);
    for (int pass = 0; pass < 2; pass++) for (String l : all) { String[] t = l.split("\t", -1); if (t[0].equals("s")) struct(t[2], Integer.decode(t[1]), t.length > 4 ? t[4] : ""); }
  }
  void struct(String name, int size, String cm) throws Exception {
    StructureDataType s = new StructureDataType(name, size);
    String[] fs = cm.split("\\|");
    s.setDescription(fs[0].trim());
    for (String f : fs) {
      String[] q = f.trim().split("\\s+", 4);
      if (!q[0].startsWith("+") || q.length < 3) continue;
      DataType d = type(q[1].replace("~", " "));
      if (d == null) { println("ERR field " + name + " " + f); continue; }
      int o = hex(q[0].substring(1));
      if (o + d.getLength() > size) { println("ERR field " + name + " " + f); continue; }
      s.replaceAtOffset(o, d, d.getLength(), q[2].replaceAll("\\W", ""), q.length > 3 ? q[3] : "");
    }
    DataType old = currentProgram.getDataTypeManager().getDataType("/" + name);
    if (old instanceof Structure q) q.replaceWith(s); else currentProgram.getDataTypeManager().addDataType(s, DataTypeConflictHandler.REPLACE_HANDLER);
  }
}
