// Dump of the Tomba! 2 research Ghidra database (Tramontane, RiSNFoX and their Ghidra server team; used with their
// permission, docs/GHIDRA_RESEARCH.md) for tools/import_ghidra.py. Ghidra 12.1.2 + the ghidra_psx_ldr extension:
//   $GHIDRA/support/analyzeHeadless PROJDIR t2 -import MAIN.EXE_US_DECOMP.gzf -noanalysis -readOnly \
//     -scriptPath tools/ghidra -postScript T2Dump.java OUTDIR -postScript T2Fields.java OUTDIR
// (the .gzf export comes from the research group; -readOnly discards the project).
// Writes OUTDIR/fields.tsv: every structure / union member (offset, name, type, size, comment).
// @category T2
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import java.io.*; import java.util.*;
public class T2Fields extends GhidraScript { @Override protected void run() throws Exception {
  PrintWriter o=new PrintWriter(new File(getScriptArgs()[0],"fields.tsv"),"UTF-8"); o.println("struct\toffset\tname\ttype\tsize\tcomment");
  Iterator<DataType> it=currentProgram.getDataTypeManager().getAllDataTypes();
  while(it.hasNext()){DataType t=it.next(); if(!(t instanceof Composite))continue;
   for(DataTypeComponent c:((Composite)t).getDefinedComponents()) o.println(t.getName()+"\t0x"+Integer.toHexString(c.getOffset())+"\t"+c.getFieldName()+"\t"+c.getDataType().getName()+"\t"+c.getLength()+"\t"+(c.getComment()==null?"":c.getComment().replace("\t"," ").replace("\n"," ")));}
  o.close();}}
