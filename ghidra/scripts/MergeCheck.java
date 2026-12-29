import ghidra.program.model.address.*;
import ghidra.program.model.pcode.*;
import java.util.*;

/** Finds variables whose C is wrong: a forced name can make the decompiler put two values that are alive at the same time into one variable.
    For every variable: is one of its values overwritten by another one while it is still read later? */
class MergeCheck {
  static List<String> run(HighFunction hf) {
    List<String> out = new ArrayList<>();
    Map<PcodeOp, int[]> pos = new IdentityHashMap<>();
    List<PcodeBlockBasic> bs = hf.getBasicBlocks();
    Map<PcodeBlock, Integer> id = new IdentityHashMap<>();
    for (int b = 0; b < bs.size(); b++) {
      id.put(bs.get(b), b);
      int n = 0;
      for (Iterator<PcodeOp> i = bs.get(b).getIterator(); i.hasNext(); ) pos.put(i.next(), new int[] {b, n++});
    }
    // two separate variables can print the same name: group by name
    Map<String, List<HighVariable>> vars = new LinkedHashMap<>();
    Set<HighVariable> seen = Collections.newSetFromMap(new IdentityHashMap<>());
    for (Iterator<PcodeOpAST> it = hf.getPcodeOps(); it.hasNext(); ) {
      PcodeOp op = it.next();
      List<Varnode> all = new ArrayList<>(Arrays.asList(op.getInputs())); if (op.getOutput() != null) all.add(op.getOutput());
      for (Varnode o : all) {
        HighVariable h = o.getHigh();
        if (h != null && h.getName() != null && !h.getName().equals("UNNAMED") && !(h instanceof HighGlobal || h instanceof HighConstant || h instanceof HighOther) && seen.add(h)) vars.computeIfAbsent(h.getName(), k -> new ArrayList<>()).add(h);
      }
    }
    for (List<HighVariable> g : vars.values()) {
      HighVariable h = g.get(0);
      List<Varnode> v = new ArrayList<>();
      for (HighVariable x : g) v.addAll(Arrays.asList(x.getInstances()));
      if (v.size() < 2 || v.size() > 400) continue;
      search:
      for (Varnode a : v) {
        if (a.getDescendants() == null) continue;
        int[] d = a.getDef() == null ? new int[] {0, -1} : pos.get(a.getDef());
        if (d == null) continue;
        // live[b] = {first, last} position in block b where the value a is still needed
        Map<Integer, Integer> liveTo = new HashMap<>();
        ArrayDeque<int[]> q = new ArrayDeque<>();
        for (Iterator<PcodeOp> i = a.getDescendants(); i.hasNext(); ) {
          PcodeOp u = i.next(); int[] p = pos.get(u);
          if (p == null) continue;
          if (u.getOpcode() == PcodeOp.MULTIEQUAL) {
            PcodeBlock b = bs.get(p[0]);
            for (int k = 0; k < u.getNumInputs(); k++) if (u.getInput(k) == a && k < b.getInSize()) q.add(new int[] {id.get(b.getIn(k)), Integer.MAX_VALUE});
          } else q.add(p);
        }
        while (!q.isEmpty()) {
          int[] p = q.poll();
          Integer old = liveTo.get(p[0]);
          if (old != null && old >= p[1]) continue;
          liveTo.put(p[0], p[1]);
          if (p[0] == d[0] && p[1] > d[1]) continue;
          if (old == null) for (int k = 0; k < bs.get(p[0]).getInSize(); k++) q.add(new int[] {id.get(bs.get(p[0]).getIn(k)), Integer.MAX_VALUE});
        }
        for (Varnode w : v) {
          if (w == a || w.getDef() == null) continue;
          PcodeOp f = w.getDef(); int[] p = pos.get(f);
          if (p == null || f.getOpcode() == PcodeOp.INDIRECT || same(w, a)) continue;
          Integer to = liveTo.get(p[0]);
          if (to == null || to <= p[1] || p[0] == d[0] && p[1] <= d[1]) continue;
          out.add(h.getName() + " value of " + (a.getDef() == null ? "entry" : a.getDef().getSeqnum().getTarget()) + " overwritten at " + f.getSeqnum().getTarget() + " key " + (h.getSymbol() == null ? "?" : Symbols.key(h.getSymbol())));
          break search;
        }
      }
    }
    return out;
  }
  /** both hold the same value (copies of each other or of one source) */
  static boolean same(Varnode a, Varnode b) { return root(a, 0) == root(b, 0); }
  static Object root(Varnode a, int n) {
    PcodeOp d = a.getDef();
    if (d == null) return a.isConstant() ? (Object) ("c" + a.getOffset()).intern() : a;
    int o = d.getOpcode();
    if (n < 12 && (o == PcodeOp.COPY || o == PcodeOp.CAST)) return root(d.getInput(0), n + 1);
    if (n < 12 && o == PcodeOp.MULTIEQUAL) { // a phi of one value
      Object r = null;
      for (int i = 0; i < d.getNumInputs(); i++) { if (d.getInput(i) == a) continue; Object x = root(d.getInput(i), n + 4); if (r == null) r = x; else if (r != x) return a; }
      return r == null ? a : r;
    }
    return a;
  }
}
