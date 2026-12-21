using System.Runtime.InteropServices;
namespace WaylithCompatibility;
static class Control84 {
 [DllImport("waylith_input84",EntryPoint="WaylithPoll84",CallingConvention=CallingConvention.Cdecl)]
 internal static extern ulong Poll();
 static ulong Dispatch()=>Poll();
 static int Main(string[] args){
   int faults=0;AppDomain.CurrentDomain.FirstChanceException+=(_,e)=>{if(e.Exception is DllNotFoundException or EntryPointNotFoundException)faults++;};
   ulong expected=ulong.Parse(args[0]);
   for(int i=0;i<10;i++)if(Dispatch()!=expected)return 2;
   Console.WriteLine("Dispatch OK "+expected+" exceptions "+faults);
   return faults==int.Parse(args[1])?0:3;
 }
}