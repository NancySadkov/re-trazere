// Writes annotated asm and decompiled C. args: <outDir> [lo hi]   (with a hex range: C with the variable table of each function)
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.pcode.*;
import ghidra.program.model.symbol.*;
import java.io.*;
import java.util.*;
import java.util.regex.*;

public class Dump extends GhidraScript {
  String rep(Instruction i, CodeUnitFormat fm) throws Exception {
    String r = fm.getRepresentationString(i);
    byte[] b = i.getBytes();
    if (b.length == 2 && (b[0] & 0xff) == 0x8e && (b[1] & 0xc0) == 0xc0) { String[] q = r.substring(4).split(","); r = "MOV " + q[1] + "," + q[0]; }
    return r;
  }
  Map<String, String> scalars = new HashMap<>();
  Map<Long, String> labels = new HashMap<>();
  /** "((byte *)table)[i]" -> "table[i]" for tables declared as arrays of that type (the cast only bridges 2-byte and 4-byte pointers) */
  String tidy(String c, Map<String, String> arrays) {
    Matcher m = Pattern.compile("\\(\\((\\w+) \\*\\)(\\w+)(?: \\+ (0x[0-9a-f]+|\\d+))?\\)\\[(?:(0x[0-9a-f]+|\\d+)\\])?").matcher(c);
    StringBuilder b = new StringBuilder();
    while (m.find()) {
      String r = m.group();
      if (m.group(1).equals(arrays.get(m.group(2)))) {
        if (m.group(3) == null) r = m.group(2) + "[" + (m.group(4) == null ? "" : m.group(4) + "]");
        else if (m.group(4) != null) r = m.group(2) + "[" + (Integer.decode(m.group(3)) + Integer.decode(m.group(4))) + "]";
        else r = "(" + m.group(2) + " + " + m.group(3) + ")[";
      }
      m.appendReplacement(b, Matcher.quoteReplacement(r));
    }
    c = m.appendTail(b).toString();
    // "*(word *)&name" -> "name" when name has that type; "(T *)(T *)x" -> "(T *)x"
    m = Pattern.compile("\\*\\((\\w+(?: \\*+)?) ?\\*\\)&(\\w+)\\b(?![\\[.])").matcher(c);
    b = new StringBuilder();
    while (m.find()) m.appendReplacement(b, Matcher.quoteReplacement(m.group(1).equals(scalars.get(m.group(2))) ? m.group(2) : m.group()));
    c = m.appendTail(b).toString().replaceAll("(\\(\\w+ \\*+\\))\\1", "$1");
    // bytes inside instructions (self-modifying code) have no data symbol; use the label placed there by maps/parts
    m = Pattern.compile("\\b[a-z]{1,3}Ram(000[0-9a-f]{5})\\b").matcher(c);
    b = new StringBuilder();
    while (m.find()) m.appendReplacement(b, labels.getOrDefault(Long.parseLong(m.group(1), 16), m.group()));
    return m.appendTail(b).toString();
  }
  /** A number in the C text gets the constant's name when every instruction of the function using that value has that same constant */
  String named(String c, Function f) {
    Map<Long, String> by = new HashMap<>();
    ghidra.program.model.symbol.EquateTable et = currentProgram.getEquateTable();
    // the body and every shared tail it jumps or falls into
    LinkedHashSet<Instruction> code = new LinkedHashSet<>();
    ArrayDeque<Instruction> todo = new ArrayDeque<>();
    for (Instruction i : currentProgram.getListing().getInstructions(f.getBody(), true)) todo.add(i);
    while (!todo.isEmpty()) {
      Instruction i = todo.poll();
      if (!code.add(i)) continue;
      List<Address> to = new ArrayList<>();
      if (i.getFallThrough() != null) to.add(i.getFallThrough());
      if (!i.getFlowType().isCall()) to.addAll(Arrays.asList(i.getFlows()));
      for (Address t : to) { Instruction n = currentProgram.getListing().getInstructionAt(t); if (n != null) todo.add(n); }
    }
    for (Instruction i : code)
      for (int o = 0; o < i.getNumOperands(); o++)
        for (Object x : i.getOpObjects(o)) if (x instanceof ghidra.program.model.scalar.Scalar v) {
          String n = null;
          for (Equate e : et.getEquates(i.getAddress())) if (((e.getValue() ^ v.getSignedValue()) & 0xffff) == 0 || e.getValue() == v.getUnsignedValue()) n = e.getName();
          long u = v.getUnsignedValue() & 0xffff;
          by.merge(u, n == null ? "" : n, (p, q) -> p.equals(q) ? p : "");
          if (u > 0xff) { by.put(u & 0xff, ""); by.put(u >> 8, ""); } // the decompiler splits packed words
        }
    // comments, strings and characters are skipped by the first alternatives
    Matcher m = Pattern.compile("(?s)/\\*.*?\\*/|//[^\n]*|\"(?:\\\\.|[^\"\\\\])*\"|'(?:\\\\.|[^'\\\\])*'|\\[\\d+\\];|(?<![\\w.])(0x[0-9a-f]{2,}|\\d{2,})\\b").matcher(c);
    StringBuilder b = new StringBuilder();
    while (m.find()) {
      String r = m.group();
      if (m.group(1) != null && m.group(1).length() < 9) { String n = by.get(Long.decode(m.group(1).startsWith("0") ? m.group(1) : m.group(1))); if (n != null && !n.isEmpty() && fits(c, m.start(1), m.end(1), n)) r = n; }
      m.appendReplacement(b, Matcher.quoteReplacement(r));
    }
    return m.appendTail(b).toString();
  }
  /** Rejects numbers the decompiler made up itself (shift counts, 16 = a shift by 4, offsets that only happen to equal the constant) */
  static boolean fits(String c, int a, int e, String n) {
    String l = c.substring(c.lastIndexOf('\n', a) + 1, a), t = c.substring(a, e);
    if (t.equals("0x1f") && l.endsWith("& ") && l.matches(".*(>>|<<).*")) return false;
    if (t.matches("0x10|16|0xff|0xffff|0x7f|0x80|0xf") || l.endsWith("| ") && t.equals("0xc0") || l.matches(".*(>>|<<)[^;,&|]*")) return false;
    if (n.startsWith("PORT_")) return l.matches(".*\\b(in|out)\\(") || l.matches(".* = ");
    if (n.startsWith("ROOM_") && l.endsWith("[") || n.endsWith("_ROWS") && l.endsWith("+ ")) return false;
    if (l.matches(".*\\* ") && t.matches("0x(20|40|80|100)")) return false;
    return !n.matches("(INT|DOS|VIDEO|MOUSE|KBD|ASCII|CHAR|SCAN|KEY)_.*") || !l.matches(".*([-+*] |\\[)");
  }
  SegFlow flow;
  /** Second export, KEY.seg.c: every access outside the normal data segment is marked, "*@b800@(uint *)screen" (?: not constant, ES: as passed by the caller) */
  static final java.lang.reflect.Method SET;
  static { try { SET = ClangToken.class.getDeclaredMethod("setText", String.class); SET.setAccessible(true); } catch (Exception e) { throw new RuntimeException(e); } }
  void markSegments(DecompileResults r, int ds) throws Exception {
    if (flow == null || r.getCCodeMarkup() == null) return;
    List<ClangNode> l = new ArrayList<>(); r.getCCodeMarkup().flatten(l);
    Set<PcodeOp> done = new HashSet<>();
    for (ClangNode x : l) {
      ClangToken t = (ClangToken) x; PcodeOp o = t.getPcodeOp(); String s = t.getText();
      if (o == null || !(t instanceof ClangOpToken) || !s.matches("[*\\[.]|->")) continue;
      boolean st = o.getOpcode() == PcodeOp.STORE, ld = o.getOpcode() == PcodeOp.LOAD;
      if (!st && !ld) continue;
      int[] v = flow.mem.get(o.getSeqnum().getTarget()); int g = v == null ? -1 : v[st ? 1 : 0];
      if (g != ds) SET.invoke(t, s + "@" + (g == -1 ? "?" : g < 0 ? "ES" : Integer.toHexString(g)) + "@");
    }
  }
  final Map<String, Map<String, String>> exported = new HashMap<>(); // function offset -> key -> name
  void readExported() throws Exception {
    String key = null;
    for (String l : java.nio.file.Files.readAllLines(java.nio.file.Paths.get("maps/programs.txt"))) if (l.startsWith(currentProgram.getName() + " ")) key = l.trim().split("\\s+")[1];
    File[] fs = new File("maps/sigs").listFiles();
    if (key == null || fs == null) return;
    for (File p : fs) if (p.getName().startsWith(key + "_")) {
      String cur = "";
      for (String l : java.nio.file.Files.readAllLines(p.toPath())) {
        String[] t = l.split("\t", -1);
        if (t[0].equals("F")) cur = t[1].trim().contains(":") ? t[1].trim() : "1000:" + t[1].trim();
        if (t[0].equals("v") && t.length > 4 && t[4].startsWith("export:")) exported.computeIfAbsent(cur, k -> new HashMap<>()).put(t[1], t[2]);
      }
    }
  }
  /** Names of variables Ghidra cannot store: a generic identifier is replaced by one that does not occur in the function */
  String exportNames(String c, Function f, HighFunction h) {
    Map<String, String> m = exported.get(f.getEntryPoint().toString());
    if (m == null || h == null) return c;
    Map<String, String> to = new HashMap<>();
    for (Map.Entry<String, String> e : m.entrySet()) if (e.getKey().startsWith("=")) to.put(e.getKey().substring(1), e.getValue());
    for (Iterator<HighSymbol> i = h.getLocalSymbolMap().getSymbols(); i.hasNext(); ) { HighSymbol y = i.next(); if (y.isNameLocked()) continue; String n = m.get(Symbols.key(y)); if (n != null) to.put(y.getName(), n); }
    for (Map.Entry<String, String> e : to.entrySet()) {
      if (Pattern.compile("\\b" + e.getValue() + "\\b").matcher(c).find()) { println("ERR export name in use " + f.getName() + " " + e.getValue()); continue; }
      c = c.replaceAll("\\b" + e.getKey() + "\\b", e.getValue());
    }
    return c;
  }
  /** The decompiler lists local variables in an order that changes from run to run: sort them by name */
  static String sorted(String c) {
    c = c.replace("\r", ""); // CR/LF on Windows
    int a = c.indexOf("\n{\n"), e = a < 0 ? -1 : c.indexOf("\n  \n", a);
    if (e < 0) return c;
    String[] l = c.substring(a + 3, e).split("\n");
    for (String x : l) if (!x.matches("  \\w[^=()]*;")) return c;
    Arrays.sort(l, Comparator.comparing(x -> x.replaceAll(".*?(\\w+) ?(\\[\\d+\\])*;$", "$1")));
    return c.substring(0, a + 3) + String.join("\n", l) + c.substring(e);
  }
  static final Map<String, String> INTS = Map.of("0x10", "INT_VIDEO", "0x13", "INT_DISK", "0x15", "INT_SYSTEM", "0x16", "INT_KEYBOARD", "0x1a", "INT_TIME", "0x21", "INT_DOS", "0x33", "INT_MOUSE");
  final Set<Integer> ret = new HashSet<>();
  /** Artefacts of the decompiler that no name or type can remove */
  String artefacts(String c, Function f) {
    for (Map.Entry<String, String> e : INTS.entrySet()) c = c.replace("swi(" + e.getKey() + ")", "swi(" + e.getValue() + ")");
    // a number that happens to equal an address inside a string: "(char *)s_text_1bb0_1b64 + 0x4c" -> 0x1bb0
    Matcher m = Pattern.compile("\\(char \\*\\)s_\\w*?_([0-9a-f]{4})_([0-9a-f]{4}) \\+ (0x[0-9a-f]+|\\d+)").matcher(c);
    StringBuilder b = new StringBuilder();
    while (m.find()) {
      int v = Integer.parseInt(m.group(2), 16) + Integer.decode(m.group(3));
      m.appendReplacement(b, v == Integer.parseInt(m.group(1), 16) ? "SEG_DGROUP" : String.format("0x%x", v));
    }
    c = m.appendTail(b).toString();
    // the pointer a software interrupt is called through has no storage a name could be attached to
    m = Pattern.compile("\\b([a-z]{1,5}Var\\d+) = \\([^=;]*\\*\\)swi\\(").matcher(c);
    Set<String> vec = new TreeSet<>();
    while (m.find()) vec.add(m.group(1));
    for (String x : vec) if (!Pattern.compile("\\b" + x + " = (?!\\([^=;]*\\*\\)swi\\()").matcher(c).find()) c = c.replaceAll("\\b" + x + "\\b", "software_int" + (vec.size() > 1 ? "_" + x.replaceAll("\\D", "") : ""));
    // "&DAT_34bf_71d3" passed on as a code pointer: the near address of a function, shown in the wrong segment
    m = Pattern.compile("(?:\\(undefined \\*\\))?&DAT_[0-9a-f]{4}_([0-9a-f]{4})\\b").matcher(c);
    b = new StringBuilder();
    while (m.find()) {
      Function g = getFunctionAt(f.getEntryPoint().getNewAddress(((SegmentedAddress) f.getEntryPoint()).getSegment() * 16L + Integer.parseInt(m.group(1), 16)));
      m.appendReplacement(b, Matcher.quoteReplacement(g != null && g.getName().startsWith("blit") ? g.getName() : m.group()));
    }
    c = m.appendTail(b).toString();
    // return addresses pushed by CALLs after the stack pointer was set to a constant show up as stores
    if (ret.isEmpty()) for (Instruction i : currentProgram.getListing().getInstructions(true)) if (i.getMnemonicString().startsWith("CALL")) ret.add(((SegmentedAddress) i.getMaxAddress()).getSegmentOffset() + 1);
    boolean fixed = false; // the function loads SP with a constant: every store of a return address is a push
    for (Instruction i : currentProgram.getListing().getInstructions(f.getBody(), true)) if (i.toString().matches("MOV SP,0x[0-9a-f]+")) fixed = true;
    b = new StringBuilder();
    for (String l : c.split("\n", -1)) {
      m = Pattern.compile("^\\s*(\\*\\(undefined2 \\*\\)(?:\\(|&stack_|0x[0-9a-f]+(?= =)).*|\\w*Stack\\w*|\\w*Ram\\w*|\\w*DAT_\\w*" + (fixed ? "|[^=]*[\\])]|\\w+" : "") + ") = (0x[0-9a-f]+|\\d+);$").matcher(l);
      if (m.find() && ret.contains(Integer.decode(m.group(2)))) continue;
      b.append(l).append("\n");
    }
    b.setLength(b.length() - 1);
    return b.toString();
  }
  public void run() throws Exception {
    String[] a = getScriptArgs();
    boolean part = a.length > 2;
    int lo = part ? Integer.parseInt(a[1], 16) : 0, hi = part ? Integer.parseInt(a[2], 16) : 0xffff;
    new File(a[0]).mkdirs();
    String nm = a[0] + "/" + currentProgram.getName().replaceAll("\\..*", "");
    PrintWriter s = new PrintWriter(nm + ".asm", "UTF-8"), c = new PrintWriter(nm + ".c", "UTF-8");
    CodeUnitFormat fm = new CodeUnitFormat(new CodeUnitFormatOptions(CodeUnitFormatOptions.ShowBlockName.NEVER, CodeUnitFormatOptions.ShowNamespace.NEVER, null,
        false, true, false, true, false, false, true, new ghidra.app.util.template.TemplateSimplifier())); // registers stay registers, not variable names;
    readExported();
    DecompInterface di = new DecompInterface();
    DecompileOptions op = new DecompileOptions();
    op.setMaxWidth(140);
    di.setOptions(op);
    di.openProgram(currentProgram);
    PrintWriter sg = null; int ds = 0;
    for (String l : java.nio.file.Files.readAllLines(java.nio.file.Paths.get("maps/programs.txt"))) if (l.startsWith(currentProgram.getName() + " ")) {
      String[] q = l.trim().split("\\s+"); ds = Integer.parseInt(q[4], 16);
      if (q.length > 5) {
        flow = new SegFlow(currentProgram, ds); File sf = new File("maps/" + q[1] + ".ss");
        if (sf.exists()) flow.ss = Integer.parseInt(java.nio.file.Files.readString(sf.toPath()).trim().split("\\s+")[0], 16);
        flow.run(x -> { }); sg = new PrintWriter(nm + ".seg.c", "UTF-8");
      }
    }
    Map<String, String> arrays = new HashMap<>();
    for (Data d : currentProgram.getListing().getDefinedData(true)) if (d.getDataType() instanceof ghidra.program.model.data.Array t && d.getLabel() != null) arrays.put(d.getLabel(), t.getDataType().getDisplayName()); else if (d.getLabel() != null) scalars.put(d.getLabel(), d.getDataType().getDisplayName());
    for (Symbol y : currentProgram.getSymbolTable().getAllSymbols(false)) if (y.getSymbolType() == SymbolType.LABEL && y.getSource() == SourceType.USER_DEFINED && y.getAddress().isMemoryAddress() && y.getParentNamespace().isGlobal()) labels.putIfAbsent(y.getAddress().getOffset(), y.getName());
    for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
      long off = ((SegmentedAddress) f.getEntryPoint()).getSegmentOffset();
      if (part && (off < lo || off > hi)) continue;
      Set<String> cl = new TreeSet<>();
      for (Reference r : getReferencesTo(f.getEntryPoint())) { Function g = getFunctionContaining(r.getFromAddress()); cl.add(g == null ? r.getFromAddress().toString() : g.getName()); }
      s.println("; ==== " + f.getName() + " @" + f.getEntryPoint() + "  <- " + cl + (f.getComment() == null ? "" : "\n;   " + f.getComment().replace("\n", "\n;   ")));
      for (Instruction i : currentProgram.getListing().getInstructions(f.getBody(), true)) {
        Symbol y = i.getPrimarySymbol();
        if (y != null && !y.getName().startsWith("prt_") && !i.getAddress().equals(f.getEntryPoint())) s.println(y.getName() + ":");
        s.println(String.format("  %04x %s", ((SegmentedAddress) i.getAddress()).getSegmentOffset(), rep(i, fm)));
      }
      s.println();
      DecompileResults r = di.decompileFunction(f, 20, monitor);
      c.println("/* " + f.getName() + " @" + f.getEntryPoint() + " */");
      c.println(r.getDecompiledFunction() == null ? "// FAILED " + r.getErrorMessage() : sorted(exportNames(named(artefacts(tidy(r.getDecompiledFunction().getC().replaceAll(" __(asm16|int_)\\w*", ""), arrays), f), f), f, r.getHighFunction())));
      if (sg != null && r.getDecompiledFunction() != null) {
        markSegments(r, ds);
        sg.println("/* " + f.getName() + " @" + f.getEntryPoint() + " */");
        sg.println(exportNames(named(artefacts(tidy(new PrettyPrinter(f, r.getCCodeMarkup(), null).print().getC().replaceAll(" __(asm16|int_)\\w*", ""), arrays), f), f), f, r.getHighFunction()));
      }
      if (r.getDecompiledFunction() == null) println("ERR decompile " + f.getName() + " @" + f.getEntryPoint() + " " + r.getErrorMessage());
      if (r.getHighFunction() != null) for (String x : MergeCheck.run(r.getHighFunction())) println("MERGED " + f.getName() + " @" + f.getEntryPoint() + " " + x);
      if (part && r.getHighFunction() != null) {
        for (Iterator<HighSymbol> i = r.getHighFunction().getLocalSymbolMap().getSymbols(); i.hasNext(); ) {
          HighSymbol h = i.next();
          if (h instanceof EquateSymbol) continue;
          c.println("//" + (h.isParameter() ? "p " : "v ") + Symbols.key(h) + "\t" + h.getName() + "\t" + h.getDataType().getDisplayName() + "\t" + h.getSize());
        }
        c.println();
      }
    }
    if (sg != null) sg.close();
    s.close();
    c.close();
  }
}
