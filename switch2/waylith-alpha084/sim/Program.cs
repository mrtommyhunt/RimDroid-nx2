namespace Waylith.Windowing {
 public enum PointerKind{Mouse}
 public enum PointerButton{Left,Right}
 public enum PhysicalKey{Escape,PageUp,PageDown,Space}
 public record struct LogicalPosition(double X,double Y);
 public interface IWindow{}
 public interface IInputInjector{
 void MovePointer(IWindow w,LogicalPosition pos,PointerKind k,int? id,float? p,TimeSpan? t);
 void PressButton(IWindow w,PointerButton b,PointerKind k,int? id,float? p,TimeSpan? t);
 void ReleaseButton(IWindow w,PointerButton b,PointerKind k,int? id,TimeSpan? t);
 void KeyDown(PhysicalKey k,TimeSpan? t);
 void KeyUp(PhysicalKey k,TimeSpan? t);
 }
 public static class Fake{public static ulong state; public static ulong Read()=>state;}
 namespace Core {
 public class PlatformBase:IWindow,IInputInjector{
 string log="";
 public IReadOnlyList<IWindow> Windows=>new IWindow[]{this};
 public IInputInjector InputInjector=>this;
 void DrainInjected(){}
 public void MovePointer(IWindow w,LogicalPosition pos,PointerKind k,int? id,float? p,TimeSpan? t)=>log+=$"M{pos.X},{pos.Y}";
 public void PressButton(IWindow w,PointerButton b,PointerKind k,int? id,float? p,TimeSpan? t)=>log+="P"+b;
 public void ReleaseButton(IWindow w,PointerButton b,PointerKind k,int? id,TimeSpan? t)=>log+="R"+b;
 public void KeyDown(PhysicalKey k,TimeSpan? t)=>log+="D"+k;
 public void KeyUp(PhysicalKey k,TimeSpan? t)=>log+="U"+k;
 static int Main(){var p=new PlatformBase();
 foreach(uint b in new uint[]{1,1,1,0,2,4,0}){Fake.state=(ulong)b<<32|10UL<<16|20UL;p.DrainInjected();}
 Console.WriteLine(p.log);return p.log=="M20,10PLeftRLeftPRightRRightDEscapeUEscape"?0:1;}
 }
 }
}