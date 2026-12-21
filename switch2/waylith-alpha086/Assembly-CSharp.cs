namespace WaylithCompatibility {
 internal static class Control84 {
   public static int draws;
   internal static void Pointer()=>draws++;
 }
}
namespace Verse {
 class Window {
   void InnerWindowOnGUI(int id) {}
   static void Main(){
     new Window().InnerWindowOnGUI(1);
     if(WaylithCompatibility.Control84.draws!=1)throw new Exception();
   }
 }
}