using System;
using System.Reflection;
using System.Collections.Generic;
namespace RimWorldWaylith;
static class Bootstrap {
    public static Func<int> Nested=()=>55;
    public static Action Tick;
    public static Action<IReadOnlyList<Assembly>> Load;
    public static void Initialize(string[] args){
        Tick=PrepatcherCompat.ApplyPendingAtFrameBoundary;
        PrepatcherCompat.Install();
        Load=PrepatcherCompat.ProcessModAssemblies;
    }
}
static class PrepatcherCompat {
    public static int Calls;
    public static void Install(){Calls++;}
    public static void ProcessModAssemblies(IReadOnlyList<Assembly> mods){Install();}
    public static void ApplyPendingAtFrameBoundary(){Calls+=2;}
}
static class Program {
    static int Main(string[] args){
        if(Bootstrap.Nested()!=55)return 4;
        Bootstrap.Initialize(args); Bootstrap.Tick(); Bootstrap.Load(Array.Empty<Assembly>()); Bootstrap.Tick();
        if(PrepatcherCompat.Calls!=0)return 1;
        Bootstrap.Load(new[]{typeof(Program).Assembly});Bootstrap.Tick();
        if(PrepatcherCompat.Calls!=3)return 2;
        if(Waylith.Profiling.ProfilerClock.UsesTimeStampCounter || Waylith.Profiling.ProfilerClock.GetTimestamp()<0)return 3;
        Console.WriteLine("Alpha055 empty, nonempty and clock PASS");return 0;
    }
}