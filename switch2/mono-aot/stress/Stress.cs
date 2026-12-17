// SPDX-License-Identifier: GPL-3.0-or-later
using System;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Threading;
namespace RimDroidNX2;
public static class Stress {
    public static int Allocation() {
        int[] values = new int[6]; int sum = 0;
        for (int i = 0; i < values.Length; i++) { values[i] = i * 2 + 1; sum += values[i]; }
        string text = new string('x', values.Length);
        return sum + text.Length;
    }
    public static int Collect() {
        byte[] survivor = new byte[1024]; survivor[0] = 42;
        for (int i = 0; i < 128; i++) { byte[] data = new byte[1024]; data[0] = (byte)i; GC.KeepAlive(data); }
        GC.Collect(); int result = survivor[0]; GC.KeepAlive(survivor); return result;
    }
    public static int Exceptions() {
        try { throw new InvalidOperationException("42"); }
        catch (InvalidOperationException ex) { return ex.Message[0] == '4' && ex.Message[1] == '2' ? (ex.Message[0]-'0')*10+ex.Message[1]-'0' : -1; }
    }
    private static T Echo<T>(T x) => x;
    public static int Generics() => Echo<int>(40) + Echo<string>("ab").Length;
    private static int ReflectTarget() => 6 * 7;
    public static int Reflection() {
        MethodInfo m = typeof(Stress).GetMethod(nameof(ReflectTarget), BindingFlags.Static | BindingFlags.NonPublic);
        return m == null ? -1 : (int)m.Invoke(null, null);
    }
    [DllImport("__Internal", EntryPoint="rd_nx_probe_native_add")]
    private static extern int NativeAdd(int a, int b);
    public static int Interop() { int n = NativeAdd(19, 21); return n + 2; }
    private static int threadResult;
    private static void Worker() { int x = 0; for (int i=1;i<=6;i++) x+=i*2; Interlocked.Exchange(ref threadResult,x); }
    public static int Threading() {
        threadResult=0;
        Thread t = new Thread(Worker); t.IsBackground=true; t.Start();
        if (!t.Join(2000)) return -2000;
        return Volatile.Read(ref threadResult);
    }
}
// Metadata regression: namespaces, generic arity, nesting, collision-prone simple names.
public class TopLevel<T> { public class Nested { } }
