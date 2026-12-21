namespace Waylith.Windowing {
 public record struct LogicalPosition(double X,double Y);
 public record struct LogicalSize(int Width,int Height);
 public enum PointerKind {Mouse}
 public enum PointerButton {Left,Right}
 public enum PhysicalKey {Escape,PageUp,PageDown,Space}
 public interface IWindow {LogicalSize Size {get;}}
 public interface IInputInjector {
   void MovePointer(IWindow w,LogicalPosition p,PointerKind k,int? a,int? b,int? c);
   void PressButton(IWindow w,PointerButton b,PointerKind k,int? a,int? d,int? c);
   void ReleaseButton(IWindow w,PointerButton b,PointerKind k,int? a,int? c);
   void KeyDown(PhysicalKey k,int? a);
   void KeyUp(PhysicalKey k,int? a);
 }
 public static class Fake {public static ulong sample; public static ulong Read()=>sample;}
 namespace Core {
   public class PlatformBase:IWindow,IInputInjector {
     public IReadOnlyList<IWindow> Windows=>new IWindow[]{this};
     public IInputInjector InputInjector=>this;
     public LogicalSize Size=>new(1920,1440);
     public void DrainInjected(){}
     LogicalPosition point;
     string order="";
     public void MovePointer(IWindow w,LogicalPosition p,PointerKind k,int? a,int? b,int? c){point=p;order+="M";}
     public void PressButton(IWindow w,PointerButton b,PointerKind k,int? a,int? d,int? c){order+="D";}
     public void ReleaseButton(IWindow w,PointerButton b,PointerKind k,int? a,int? c){order+="U";}
     public void KeyDown(PhysicalKey k,int? a){}
     public void KeyUp(PhysicalKey k,int? a){}
     static void Main(){
       var p=new PlatformBase();
       foreach(ulong touch in new[]{0UL,1UL<<48}){
         p.order="";
         Fake.sample=1279UL|(719UL<<16);p.DrainInjected();
         Fake.sample|=touch|(1UL<<32);p.DrainInjected();
         Fake.sample&=0xffffffffUL;p.DrainInjected();
         if(p.order!="MMDMU"||p.point!=new LogicalPosition(1919,1439))throw new Exception(p.order+p.point);
         Fake.sample=0;p.DrainInjected();
         if(p.point!=default)throw new Exception();
       }
     }
   }
 }
}