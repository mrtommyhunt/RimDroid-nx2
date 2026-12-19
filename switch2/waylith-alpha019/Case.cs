// SPDX-License-Identifier: GPL-3.0-or-later
using System;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;
public static class Case {
    public static int Main() {
#if ALLOCATION
        var a=new int[1024];
        for(int i=0;i<a.Length;i++) a[i]=i;
        int sum=0;
        foreach(int x in a) sum+=x;
        return sum==523776?42:1;
#elif COLLECT
        var roots=new byte[1][];
        GC.Collect();
        roots[0]=new byte[128];
        roots[0][127]=42;
        int before=GC.CollectionCount(0);
        GC.Collect(0);
        return GC.CollectionCount(0)>before?roots[0][127]:2;
#elif EXCEPTIONS
        try { Raise(); return 3; } catch(InvalidOperationException) { return 42; }
#elif GENERICS
        return Identity<int>(40)+Identity<int[]>(new int[]{2})[0];
#elif REFLECTION
        var m=typeof(Case).GetMethod("Reflected");
        return m!=null && m.Invoke(null,null) is int answer?answer:4;
#elif DEPENDENCY
        return WaylithHelper.PlusTwo(40);
#elif INTEROP
        return NativeAdd(17,25);
#else
#error select a case
#endif
    }
#if EXCEPTIONS
    [MethodImpl(MethodImplOptions.NoInlining)]
    private static void Raise() { throw new InvalidOperationException(); }
#elif GENERICS
    [MethodImpl(MethodImplOptions.NoInlining)]
    private static T Identity<T>(T value) => value;
#elif REFLECTION
    public static int Reflected() => 42;
#elif INTEROP
    [DllImport("WaylithLocal",EntryPoint="Rd19Add",ExactSpelling=true,CallingConvention=CallingConvention.Cdecl)]
    private static extern int NativeAdd(int x,int y);
#endif
}
