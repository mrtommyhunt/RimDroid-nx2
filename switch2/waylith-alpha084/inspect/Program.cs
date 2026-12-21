using dnlib.DotNet;
using System.Text.RegularExpressions;
if(args.Length!=2){Console.Error.WriteLine("Inspect84 <game folder> <new report>");return 1;}
using var m=ModuleDefMD.Load(Path.Combine(args[0],"Waylith.Windowing.dll"));
using var w=new StreamWriter(new FileStream(args[1],FileMode.CreateNew,FileAccess.Write));
w.WriteLine(m.Assembly.FullName);
foreach(var t in m.GetTypes()){
 bool off=t.FullName.Contains("Offscreen",StringComparison.OrdinalIgnoreCase);
 bool core=Regex.IsMatch(t.Name.String,"^(PlatformBase|WindowBase|IWindow|IPlatform|EventRecord|InputInjector|IInputInjector|InputEvent|PointerEvent|MouseEvent)$");
 bool data=Regex.IsMatch(t.Name.String,"^(MouseButton|PointerButton|Key|KeyCode|PhysicalKey|Modifiers|KeyModifiers|KeyState|ButtonState|PointerType|InputModifiers|MouseButtonEvent|Point|PointD|Position|Vector2|EventKind|EventType|ScrollUnit|MouseButtonState)$");
 if(!off&&!core&&!data&&!t.Name.String.Contains("Inject"))continue;
 w.WriteLine("TYPE "+t.FullName+" : "+t.BaseType);
 foreach(var f in t.Fields)w.WriteLine("  "+f.FieldType+" "+f.Name+" "+f.Constant?.Value);
 foreach(var fn in t.Methods){
 w.WriteLine(fn.MDToken+" "+fn.Attributes+" "+fn.FullName);
 if(fn.HasBody&&Regex.IsMatch(fn.Name.String,"^(DrainInjected|PumpEvents|Enqueue|Inject.*|Report(Pointer|Mouse).*|CreateWindowCore|SetCursorCore|DeliverToHandler|Iterate|RunIteration|SetFocus|get_.*Windows)$")){
 foreach(var i in fn.Body.Instructions)w.WriteLine("   "+i.OpCode+" "+(i.Operand is IMethod or IField or ITypeDefOrRef?i.Operand.ToString():""));
 }
 }
}
Console.WriteLine("Input API report created: "+args[1]);return 0;