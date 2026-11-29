import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.address.*;
import java.io.*;

public class DumpAt extends GhidraScript {
    public void run() throws Exception {
        String[] a = getScriptArgs();
        String out = a[0];
        for (int i = 1; i < a.length; i++) {
            Address ad = currentProgram.getAddressFactory().getAddress(a[i]);
            Function f = getFunctionAt(ad);
            if (f == null) {
                disassemble(ad);
                f = createFunction(ad, "sub_" + a[i]);
                println("created " + a[i] + " -> " + f);
            }
        }
        PrintWriter pw = new PrintWriter(new FileWriter(out));
        DecompInterface di = new DecompInterface();
        di.setOptions(new DecompileOptions());
        di.openProgram(currentProgram);
        for (int i = 1; i < a.length; i++) {
            Address ad = currentProgram.getAddressFactory().getAddress(a[i]);
            Function f = getFunctionAt(ad);
            pw.println("/* ==== " + (f==null?"?":f.getName()) + " @ " + a[i] + " ==== */");
            if (f != null) {
                DecompileResults r = di.decompileFunction(f, 120, monitor);
                if (r != null && r.decompileCompleted() && r.getDecompiledFunction() != null)
                    pw.println(r.getDecompiledFunction().getC());
                else pw.println("// failed: " + (r==null?"null":r.getErrorMessage()));
            }
            pw.println();
        }
        pw.close();
        println("wrote " + out);
    }
}
