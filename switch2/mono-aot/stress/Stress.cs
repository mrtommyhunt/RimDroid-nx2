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
    public static int CollectRepeated() {
        byte[] survivor = new byte[1024]; survivor[0]=42;
        for(int g=0;g<4;g++) {
            for(int i=0;i<32;i++){byte[] v=new byte[1024];v[0]=(byte)i;GC.KeepAlive(v);}
            GC.Collect(); if(survivor[0]!=42)return -1;
        }
        int n=survivor[0];GC.KeepAlive(survivor);return n;
    }
    public static int Ping() => 42;
    public static int DelegateOnly() { Func<int> f=Ping; return f(); }
    [DllImport("__Internal", EntryPoint="rd_nx_thread_trace")]
    private static extern void ThreadTrace(int stage);
    public static int ThreadConstruct() {
        ThreadTrace(1); Thread t=new Thread(Worker); ThreadTrace(2);
        return t.IsAlive ? -1 : 42;
    }
    private static int threadResult;
    private static void Worker() { ThreadTrace(5); int x = 0; for (int i=1;i<=6;i++) x+=i*2; Interlocked.Exchange(ref threadResult,x); ThreadTrace(6); }
    public static int Threading() {
        threadResult=0;
        ThreadTrace(1); Thread t = new Thread(Worker); ThreadTrace(2); t.IsBackground=true; ThreadTrace(3); t.Start(); ThreadTrace(4);
        if (!t.Join(2000)) return -2000; ThreadTrace(7);
        return Volatile.Read(ref threadResult);
    }
}
// Metadata regression: namespaces, generic arity, nesting, collision-prone simple names.
public class TopLevel<T> { public class Nested { } }
