// Applies maps/sigs/KEY*.sig: signatures, locals and named constants. args: maps [lo hi]   (hex range limits the locals)
//   F addr                              starts a function
//   r type storage                      return value. storage: AX, AL, ZF, DX:AX ...; or a register list that becomes a
//                                       struct: "r CombatStats AL:to_hit:b,AH:parry:b,BL:die:b"
//   p type storage name comment         parameter, in order. storage: register, ES:DI (far pointer), s4 (stack offset)
//   v key name type comment             local (same key twice: the next variable with that key); key as printed by Dump ("AX:4310", "s-4", "#hash:4310"); type "-" keeps it
//                                       comment "export:...": Ghidra cannot store the name, only Dump writes it (key also "=genericName")
//   e addr CONST                        the constant of that value used by the instruction at addr
import ghidra.app.decompiler.*;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.lang.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.pcode.*;
import ghidra.program.model.scalar.Scalar;
import ghidra.program.model.symbol.*;
import java.io.*;
import java.util.*;

public class Symbols extends BuildMap {
  static class Fn { Address a; String ret, rst; List<String[]> ps = new ArrayList<>(), vs = new ArrayList<>(); boolean sig; }

  static String key(HighSymbol h) {
    SymbolEntry e = h.getFirstWholeMap();
    String pc = h.getPCAddress() == null ? "0" : String.format("%x", ((SegmentedAddress) h.getPCAddress()).getSegmentOffset());
    if (e instanceof DynamicEntry d) return String.format("#%x:%s", d.getHash(), pc);
    VariableStorage v = h.getStorage();
    if (v.isStackStorage()) { int o = v.getStackOffset(); return "s" + (o < 0 ? "-" + Integer.toHexString(-o) : Integer.toHexString(o)); }
    StringBuilder s = new StringBuilder();
    if (v.getVarnodes() != null) for (Varnode n : v.getVarnodes()) { Register r = h.getProgram().getRegister(n.getAddress(), n.getSize()); s.append(s.length() > 0 ? "+" : "").append(r != null ? r.getName() : n.getAddress().toString()); }
    return s + ":" + pc;
  }
  Varnode reg(String n) throws Exception {
    Register r = currentProgram.getRegister(n.trim());
    if (r == null) throw new Exception("no register " + n);
    return new Varnode(r.getAddress(), r.getMinimumByteSize());
  }
  VariableStorage storage(String s, DataType d) throws Exception {
    if (s.matches("s-?[0-9a-f]+")) return new VariableStorage(currentProgram, Integer.parseInt(s.substring(1), 16), d.getLength());
    List<Varnode> v = new ArrayList<>();
    for (String r : s.split(":")) v.add(reg(r));
    return new VariableStorage(currentProgram, v.toArray(new Varnode[0]));
  }

  public void run() throws Exception {
    String[] g = getScriptArgs(), q = null;
    for (String l : lines(g[0] + "/programs.txt")) if (l.startsWith(currentProgram.getName() + " ")) q = l.trim().split("\\s+");
    if (q == null) return;
    String b = g[0] + "/" + q[1];
    sp = (SegmentedAddressSpace) currentProgram.getAddressFactory().getDefaultAddressSpace();
    cs = hex(q[2]);
    ds = hex(q[4]);
    int lo = g.length > 2 ? hex(g[1]) : 0, hi = g.length > 2 ? hex(g[2]) : 0xffff;
    if (consts.isEmpty()) types(b);
    Map<Address, Fn> fs = new LinkedHashMap<>();
    List<String[]> eq = new ArrayList<>();
    File[] ps = new File(g[0], "sigs").listFiles();
    if (ps == null) return;
    Arrays.sort(ps);
    for (File p : ps) {
      if (!p.getName().matches(q[1] + "(_\\w+)?\\.sig")) continue;
      Fn f = null;
      for (String l : lines(p.getPath())) {
        String[] t = l.split("\t", -1);
        try {
          switch (t[0]) {
            case "F": Address a = t[1].contains(":") ? at(hex(t[1].split(":")[0]), hex(t[1].split(":")[1])) : at(cs, hex(t[1])); f = fs.computeIfAbsent(a, k -> new Fn()); f.a = a; break;
            case "r": f.ret = t[1]; f.rst = t.length > 2 ? t[2] : ""; f.sig = true; break;
            case "p": f.ps.add(t); f.sig = true; break;
            case "v": if (t.length < 5 || !t[4].startsWith("export:")) f.vs.add(t); break;
            case "e": eq.add(t); break;
          }
        } catch (Exception e) { println("ERR sig " + p.getName() + " " + l + " :: " + e); }
      }
    }
    // forget what an earlier run stored, so that the files are the only source
    for (Function f : currentProgram.getFunctionManager().getFunctions(true)) for (Variable v : f.getLocalVariables()) if (v.getSource() == SourceType.USER_DEFINED) f.removeVariable(v);
    int ns = 0, nv = 0, miss = 0, ne = 0;
    for (Fn x : fs.values()) {
      if (!x.sig) continue;
      Function f = getFunctionAt(x.a);
      if (f == null) { println("ERR sig no function " + x.a); continue; }
      try {
        DataType rt = VoidDataType.dataType;
        VariableStorage rs = VariableStorage.VOID_STORAGE;
        if (x.ret != null && !x.ret.equals("void")) {
          if (x.rst.matches(".*:.*:.*")) {
            String[] m = x.rst.split(",");
            StructureDataType st = new StructureDataType(x.ret, 0);
            Varnode[] vn = new Varnode[m.length];
            for (int i = 0; i < m.length; i++) {
              String[] c = m[i].trim().split(":");
              Varnode r = reg(c[0]);
              DataType d = type(c.length > 2 ? c[2] : r.getSize() == 1 ? "byte" : "uint");
              if (d == null || d.getLength() != r.getSize()) throw new Exception("field " + m[i]);
              st.add(d, c[1], "returned in " + c[0]);
              vn[m.length - 1 - i] = r;
            }
            DataType o = currentProgram.getDataTypeManager().getDataType("/" + x.ret);
            if (o instanceof Structure z) { if (!z.isEquivalent(st)) z.replaceWith(st); rt = z; } else rt = currentProgram.getDataTypeManager().addDataType(st, DataTypeConflictHandler.REPLACE_HANDLER);
            rs = new VariableStorage(currentProgram, vn);
          } else { rt = type(x.ret); if (rt == null) throw new Exception("type " + x.ret); rs = storage(x.rst, rt); }
        }
        List<Variable> pl = new ArrayList<>();
        for (String[] t : x.ps) {
          DataType d = type(t[1]);
          if (d == null) throw new Exception("type " + t[1]);
          ParameterImpl pi = new ParameterImpl(t[3], d, storage(t[2], d), currentProgram, SourceType.USER_DEFINED);
          if (t.length > 4 && !t[4].isEmpty()) pi.setComment(t[4]);
          pl.add(pi);
        }
        f.updateFunction(f.getCallingConventionName(), new ReturnParameterImpl(rt, rs, currentProgram), pl, Function.FunctionUpdateType.CUSTOM_STORAGE, true, SourceType.USER_DEFINED);
        ns++;
      } catch (Exception e) { println("ERR sig " + f.getName() + " @" + x.a + " :: " + e.getMessage()); }
    }
    EquateTable et = currentProgram.getEquateTable();
    List<String> old = new ArrayList<>();
    for (Iterator<Equate> i = et.getEquates(); i.hasNext(); ) old.add(i.next().getName());
    for (String o : old) et.removeEquate(o);
    for (String[] t : eq) {
      Long v = consts.get(t[2].trim());
      Instruction in = getInstructionAt(t[1].contains(":") ? at(hex(t[1].split(":")[0]), hex(t[1].split(":")[1])) : at(cs, hex(t[1])));
      if (v == null || in == null) { println("ERR equate " + String.join(" ", t)); continue; }
      boolean ok = false;
      for (int o = 0; o < in.getNumOperands(); o++) for (Object ob : in.getOpObjects(o)) if (ob instanceof Scalar c && !ok) {
        long m = c.bitLength() >= 64 ? -1 : (1L << c.bitLength()) - 1;
        if ((c.getUnsignedValue() & m) != (v & m)) continue;
        String nm = t[2].trim();
        Equate e = et.getEquate(nm);
        long val = c.isSigned() ? c.getSignedValue() : c.getUnsignedValue();
        if (e != null && e.getValue() != val) { nm += "_" + c.bitLength(); e = et.getEquate(nm); }
        if (e == null) e = et.createEquate(nm, val);
        e.addReference(in.getMinAddress(), o);
        // one constant can occur in several p-code operations of the instruction
        Set<Long> hs = new TreeSet<>();
        for (long h : SegHash.calcConstantHash(in, val)) hs.add(h);
        for (long h : hs) e.addReference(h, in.getMinAddress());
        ok = true;
        ne++;
      }
      if (!ok) println("ERR equate value not used at " + String.join(" ", t) + " = " + v);
    }
    DecompInterface di = new DecompInterface();
    di.openProgram(currentProgram);
    for (Fn x : fs.values()) {
      Function f = getFunctionAt(x.a);
      long off = ((SegmentedAddress) x.a).getSegmentOffset();
      if (f == null || x.vs.isEmpty() || off < lo || off > hi) continue;
      Set<String> byHash = new TreeSet<>(); // names that covered two values alive at the same time (wrong C): stored for one value only
      List<String[]> todo = null;
      int done = 0;
      for (int round = 0; round < 5; round++) {
      if (round > 0) for (Variable v : f.getLocalVariables()) if (v.getSource() == SourceType.USER_DEFINED) f.removeVariable(v);
      nv -= done; done = 0;
      todo = new ArrayList<>(x.vs);
      for (int pass = 0; pass < 12 && !todo.isEmpty(); pass++) {
        HighFunction hf = di.decompileFunction(f, 20, monitor).getHighFunction();
        if (hf == null) break;
        Map<String, HighSymbol> m = new HashMap<>();
        Set<String> used = new HashSet<>(), shared = new HashSet<>(); // several variables can print the same key: a repeated v line names the next one
        for (Iterator<HighSymbol> i = hf.getLocalSymbolMap().getSymbols(); i.hasNext(); ) { HighSymbol h = i.next(); if (h.isParameter()) continue; String k = key(h); HighSymbol o = m.putIfAbsent(k, h); if (o != null) { shared.add(k); if (o.isNameLocked() && !h.isNameLocked()) m.put(k, h); } }
        int n = todo.size();
        for (Iterator<String[]> i = todo.iterator(); i.hasNext(); ) {
          String[] t = i.next();
          HighSymbol h = m.get(t[1]);
          if (h == null || used.contains(t[1])) continue;
          if (h.isNameLocked() && !h.getName().equals(t[2]) && shared.contains(t[1])) continue; // all of them are named
          used.add(t[1]);
          try {
            DataType d = t.length < 4 || t[3].isEmpty() || t[3].equals("-") ? null : type(t[3]);
            if (d != null && d.getLength() != h.getSize()) { println("ERR local size " + f.getName() + " " + String.join(" ", t) + " is " + h.getSize()); d = null; }
            HighVariable hv = h.getHighVariable();
            boolean clash = shared.contains(t[1]) || byHash.contains(t[2]); // same register and first use as an argument: a normal local would replace the argument
            if (h.getPCAddress() == null || h.getPCAddress().equals(f.getEntryPoint())) for (Parameter pr : f.getParameters()) if (pr.getVariableStorage().intersects(h.getStorage())) clash = true;
            if (hv != null && (clash || h.getStorage().isHashStorage() || hv.requiresDynamicStorage())) {
              Varnode rep = hv.getRepresentative();
              SegHash sh = new SegHash(rep, hf);
              if (sh.getHash() == 0) throw new Exception("no unique hash");
              DataType nd = d != null ? d : h.getDataType();
              VariableStorage vs = new VariableStorage(currentProgram, ghidra.program.model.address.AddressSpace.HASH_SPACE.getAddress(sh.getHash()), nd.getLength());
              f.addLocalVariable(new LocalVariableImpl(t[2], (int) sh.getAddress().subtract(f.getEntryPoint()), nd, vs, true, currentProgram, SourceType.USER_DEFINED), SourceType.USER_DEFINED);
            } else HighFunctionDBUtil.updateDBVariable(h, t[2], d, SourceType.USER_DEFINED);
            nv++;
            done++;
          } catch (Exception e) { println("ERR local " + f.getName() + " " + String.join(" ", t) + " :: " + e.getMessage()); }
          i.remove();
        }
        if (todo.size() == n) break;
      }
      HighFunction hf = di.decompileFunction(f, 20, monitor).getHighFunction();
      boolean more = false;
      if (hf != null) for (String c : MergeCheck.run(hf)) more |= byHash.add(c.split(" ")[0]);
      if (!more) break;
      }
      if (!byHash.isEmpty()) println("BYHASH " + f.getName() + " @" + x.a + " " + byHash);
      for (String[] t : todo) { miss++; println("NOVAR " + f.getName() + " @" + x.a + " " + t[1] + " " + t[2]); }
    }
    println("SYMBOLS sigs=" + ns + " locals=" + nv + " missing=" + miss + " equates=" + ne);
  }
}
