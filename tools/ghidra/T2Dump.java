// Dump of the Tomba! 2 research Ghidra database (Tramontane, RiSNFoX and their Ghidra server team; used with their
// permission, docs/GHIDRA_RESEARCH.md) for tools/import_ghidra.py. Ghidra 12.1.2 + the ghidra_psx_ldr extension:
//   $GHIDRA/support/analyzeHeadless PROJDIR t2 -import MAIN.EXE_US_DECOMP.gzf -noanalysis -readOnly \
//     -scriptPath tools/ghidra -postScript T2Dump.java OUTDIR -postScript T2Fields.java OUTDIR
// (the .gzf export comes from the research group; -readOnly discards the project).
// Writes OUTDIR/functions.tsv, data.tsv, comments.tsv, types.h, types.tsv. A second argument "decomp" also
// writes decompile.c (Ghidra's C of the named functions): a local reference only, never committed.
// @category T2
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import ghidra.program.model.data.*;
import ghidra.program.model.address.*;
import java.io.*;
import java.util.*;

public class T2Dump extends GhidraScript {
    String esc(String s){ return s==null?"":s.replace("\\","\\\\").replace("\t","\\t").replace("\n","\\n").replace("\r",""); }
    @Override protected void run() throws Exception {
        String[] a = getScriptArgs();
        File dir = new File(a[0]); dir.mkdirs();
        boolean decomp = a.length>1 && a[1].equals("decomp");
        Listing L = currentProgram.getListing();
        PrintWriter f = new PrintWriter(new File(dir,"functions.tsv"),"UTF-8");
        f.println("entry\tname\tsource\tsignature\tsize\tcalls\tdatarefs");
        List<Function> user = new ArrayList<>();
        for (Function fn : currentProgram.getFunctionManager().getFunctions(true)) {
            SourceType st = fn.getSymbol().getSource();
            StringBuilder calls=new StringBuilder(), drefs=new StringBuilder();
            Set<String> seen=new TreeSet<>();
            for (Function c: fn.getCalledFunctions(monitor)) seen.add(c.getName());
            calls.append(String.join(",",seen));
            Set<String> ds=new TreeSet<>();
            for (Address ad: fn.getBody().getAddresses(true)) {
                for (Reference r: currentProgram.getReferenceManager().getReferencesFrom(ad)) {
                    if (!r.getReferenceType().isData()) continue;
                    Symbol s = currentProgram.getSymbolTable().getPrimarySymbol(r.getToAddress());
                    if (s!=null && s.getSource()!=SourceType.DEFAULT && s.getSymbolType()!=SymbolType.FUNCTION) ds.add(s.getName()+"@"+r.getToAddress());
                }
            }
            drefs.append(String.join(",",ds));
            f.println(fn.getEntryPoint()+"\t"+esc(fn.getName())+"\t"+st+"\t"+esc(fn.getPrototypeString(false,false))+"\t"+fn.getBody().getNumAddresses()+"\t"+calls+"\t"+drefs);
            if (st==SourceType.USER_DEFINED || st==SourceType.IMPORTED) user.add(fn);
        }
        f.close();
        PrintWriter d = new PrintWriter(new File(dir,"data.tsv"),"UTF-8");
        d.println("address\tname\tsource\tdatatype\tsize");
        for (Symbol s : currentProgram.getSymbolTable().getAllSymbols(true)) {
            if (s.getSymbolType()==SymbolType.FUNCTION || s.getSource()==SourceType.DEFAULT) continue;
            if (s.getSymbolType()!=SymbolType.LABEL || !s.getAddress().isMemoryAddress()) continue;
            Data dt = L.getDataAt(s.getAddress());
            d.println(s.getAddress()+"\t"+esc(s.getName(true))+"\t"+s.getSource()+"\t"+(dt==null?"":esc(dt.getDataType().getPathName()))+"\t"+(dt==null?0:dt.getLength()));
        }
        d.close();
        PrintWriter c = new PrintWriter(new File(dir,"comments.tsv"),"UTF-8");
        c.println("address\tkind\ttext");
        CommentType[] kinds = CommentType.values();
        for (Address ad : L.getCommentAddressIterator(currentProgram.getMemory(), true)) {
            for (CommentType k: kinds) { String t=L.getComment(k,ad); if(t!=null) c.println(ad+"\t"+k+"\t"+esc(t)); }
        }
        for (Function fn : currentProgram.getFunctionManager().getFunctions(true))
            if (fn.getComment()!=null) c.println(fn.getEntryPoint()+"\tFUNCTION\t"+esc(fn.getComment()));
        c.close();
        DataTypeManager dtm = currentProgram.getDataTypeManager();
        List<DataType> types = new ArrayList<>();
        Iterator<DataType> it = dtm.getAllDataTypes();
        while (it.hasNext()) { DataType t = it.next();
            if (t instanceof Structure || t instanceof Union || t instanceof ghidra.program.model.data.Enum || t instanceof TypeDef || t instanceof FunctionDefinition) types.add(t); }
        try (PrintWriter th = new PrintWriter(new File(dir,"types.h"),"UTF-8")) {
            new DataTypeWriter(dtm, th, false).write(types, monitor);
        }
        PrintWriter tl = new PrintWriter(new File(dir,"types.tsv"),"UTF-8");
        tl.println("path\tkind\tsize\tnfields");
        for (DataType t: types) tl.println(esc(t.getPathName())+"\t"+t.getClass().getSimpleName()+"\t"+t.getLength()+"\t"+(t instanceof Composite?((Composite)t).getNumComponents():0));
        tl.close();
        println("dumped "+dir);
        if (decomp) {
            DecompInterface di = new DecompInterface(); di.openProgram(currentProgram);
            PrintWriter o = new PrintWriter(new File(dir,"decompile.c"),"UTF-8");
            for (Function fn: user) { monitor.checkCancelled();
                DecompileResults r = di.decompileFunction(fn, 30, monitor);
                o.println("// ==== "+fn.getName()+" @ "+fn.getEntryPoint());
                o.println(r!=null&&r.decompileCompleted()? r.getDecompiledFunction().getC() : "// (failed)"); }
            o.close();
        }
    }
}
