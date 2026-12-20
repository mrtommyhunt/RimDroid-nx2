namespace Waylith.Profiling;
public static class ProfilerClock {
    public static readonly bool UsesTimeStampCounter=HasInvariantTimeStampCounter();
    static bool HasInvariantTimeStampCounter()=>true;
    public static long GetTimestamp()=>UsesTimeStampCounter ? -1 : System.Diagnostics.Stopwatch.GetTimestamp();
    public static object Marker()=>typeof(WaylithPort.Map);
}