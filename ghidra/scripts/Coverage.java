// Reports function count and non-instruction gaps in the code range. args: <codeSegHex> <codeEndHex>
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
public class Coverage extends GhidraScript {
  public void run() throws Exception {
    String[] a = null; for (String l : java.nio.file.Files.readAllLines(new java.io.File(getScriptArgs()[0]+"/programs.txt").toPath())) if (l.startsWith(currentProgram.getName()+" ")) { String[] q=l.trim().split("\\s+"); a=new String[]{q[2],q[3]}; }
    SegmentedAddressSpace sp = (SegmentedAddressSpace) currentProgram.getAddressFactory().getDefaultAddressSpace();
    int seg = Integer.parseInt(a[0],16), end = Integer.parseInt(a[1],16);
    int fn=0, un=0; for (Function f : currentProgram.getFunctionManager().getFunctions(true)) { fn++; if (f.getName().startsWith("FUN_")) un++; }
    int code=0, nofn=0; StringBuilder sb=new StringBuilder(), orph=new StringBuilder(); int gs=-1;
    for (int i=0;i<end;) {
      Address p = sp.getAddress(seg,i); Instruction in = getInstructionContaining(p);
      Data d = in==null ? getDataContaining(p) : null; boolean def = d!=null && d.isDefined();
      if (in!=null || def) { if (gs>=0) { sb.append(String.format(" %04x-%04x", gs, i-1)); gs=-1; } }
      if (in!=null) { code+=in.getLength(); if (getFunctionContaining(p)==null) { nofn+=in.getLength(); if (getFunctionContaining(in.getPrevious()==null?p:in.getPrevious().getAddress())!=null || in.getPrevious()==null || !in.getPrevious().getMaxAddress().next().equals(p)) orph.append(String.format(" %04x",i)); } i+=in.getLength(); }
      else { if (!def && gs<0) gs=i; i += def ? Math.max(1,d.getLength()) : 1; }
    }
    if (gs>=0) sb.append(String.format(" %04x-%04x", gs, end-1));
    println("COVER "+currentProgram.getName()+" funcs="+fn+" unnamed="+un+" codebytes="+code+"/"+end+" outsideFn="+nofn+" orphans:"+orph+" gaps:"+sb);
  }
}
