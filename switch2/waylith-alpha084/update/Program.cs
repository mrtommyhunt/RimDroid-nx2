// SPDX-License-Identifier: GPL-3.0-or-later
using dnlib.DotNet;
using dnlib.DotNet.Emit;
using dnlib.DotNet.Writer;
using System.Security.Cryptography;
using static dnlib.DotNet.Emit.OpCodes;
class Update {
 static void Check(bool ok,string s){if(!ok)throw new InvalidDataException(s);}
 static string Hash(byte[] data)=>Convert.ToHexString(SHA256.HashData(data)).ToLowerInvariant();
 static MethodDef Fn(TypeDef t,string n,int count)=>t.Methods.Single(x=>x.Name==n&&x.MethodSig.Params.Count==count);
 static int EnumVal(TypeDef t,params string[] names){
    foreach(var name in names)foreach(var f in t.Fields)if(f.Name==name&&f.HasConstant)return Convert.ToInt32(f.Constant.Value);
    throw new InvalidDataException(t.FullName+" needs "+names[0]+" available "+string.Join(",",t.Fields.Select(f=>f.Name.String)));
 }
 static void Window(ModuleDefMD m,bool test){
   TypeDef T(string s)=>m.GetTypes().Single(t=>t.FullName=="Waylith.Windowing."+s);
   var platform=T("Core.PlatformBase");var drain=Fn(platform,"DrainInjected",0);
   var window=T("IWindow");var injector=T("IInputInjector");
   var move=Fn(injector,"MovePointer",6);var press=Fn(injector,"PressButton",6);var release=Fn(injector,"ReleaseButton",5);
   var mouse=EnumVal(T("PointerKind"),"Mouse");var left=EnumVal(T("PointerButton"),"Left");var right=EnumVal(T("PointerButton"),"Right");
   var pos=T("LogicalPosition");
   foreach(var c in pos.Methods.Where(x=>x.IsInstanceConstructor))Console.WriteLine("Position "+c.FullName);
   var xy=pos.Methods.Single(x=>x.IsInstanceConstructor&&x.MethodSig.Params.Count==2&&x.MethodSig.Params.All(p=>p.ElementType is ElementType.R4 or ElementType.R8 or ElementType.I4));
   var windows=Fn(platform,"get_Windows",0);var get=Fn(platform,"get_InputInjector",0);
   var host=new TypeDefUser("WaylithCompatibility","Control84",m.CorLibTypes.Object.TypeDefOrRef){Attributes=TypeAttributes.Abstract|TypeAttributes.Sealed};
   m.Types.Add(host);
   var poll=new MethodDefUser("Poll",MethodSig.CreateStatic(m.CorLibTypes.UInt64),MethodImplAttributes.PreserveSig,MethodAttributes.Static|MethodAttributes.Assembly|MethodAttributes.PinvokeImpl);
   poll.ImplMap=new ImplMapUser(new ModuleRefUser(m,"waylith_input84"),"WaylithPoll84",PInvokeAttributes.CallConvCdecl|PInvokeAttributes.NoMangle);
   host.Methods.Add(poll);
   var run=new MethodDefUser("Dispatch",MethodSig.CreateStatic(m.CorLibTypes.Void,platform.ToTypeSig()),MethodAttributes.Static|MethodAttributes.Assembly);
   host.Methods.Add(run);
   var body=run.Body=new CilBody{InitLocals=true};var il=body.Instructions;
   Local Temp(TypeSig t){var v=new Local(t);body.Variables.Add(v);return v;}
   var api=Temp(injector.ToTypeSig());var win=Temp(window.ToTypeSig());var state=Temp(m.CorLibTypes.UInt64);
   var old=new FieldDefUser("Previous",new FieldSig(m.CorLibTypes.UInt64),FieldAttributes.Static|FieldAttributes.Private);host.Fields.Add(old);
   void E(OpCode op)=>il.Add(Instruction.Create(op));
   void I(int i)=>il.Add(Instruction.CreateLdcI4(i));
   void L(Local x)=>il.Add(Instruction.Create(Ldloc,x));
   void S(Local x)=>il.Add(Instruction.Create(Stloc,x));
   void C(IMethod x)=>il.Add(Instruction.Create(Callvirt,x));
   void Jump(OpCode op,Instruction label)=>il.Add(Instruction.Create(op,label));
   var end=Instruction.Create(Ret);
   E(Ldarg_0);C(windows);
   var list=Temp(windows.ReturnType);S(list);
   var collection=new TypeRefUser(m,"System.Collections.Generic","IReadOnlyCollection`1",(IResolutionScope)((GenericInstSig)windows.ReturnType).GenericType.TypeDefOrRef.DefinitionAssembly);
   var coll=new TypeSpecUser(new GenericInstSig(new ClassSig(collection),window.ToTypeSig()));
   L(list);C(new MemberRefUser(m,"get_Count",MethodSig.CreateInstance(m.CorLibTypes.Int32),coll));Jump(Brfalse,end);
   L(list);I(0);C(new MemberRefUser(m,"get_Item",MethodSig.CreateInstance(new GenericVar(0),m.CorLibTypes.Int32),new TypeSpecUser(windows.ReturnType)));
   S(win);L(win);Jump(Brfalse,end);
   E(Ldarg_0);C(get);S(api);L(api);Jump(Brfalse,end);
   il.Add(Instruction.Create(Call,test?Fn(T("Fake"),"Read",0):poll));S(state);
   void DefaultArgs(MethodDef fn,int start){
     foreach(var p in fn.MethodSig.Params.Skip(start)){
       Check(p.FullName.StartsWith("System.Nullable"),fn.FullName);L(Temp(p));
     }
   }
   void Old()=>il.Add(Instruction.Create(Ldsfld,old));
   void Axis(int i){
     L(state);if(i==1){I(16);E(Shr_Un);}E(Conv_U2);
     if(xy.MethodSig.Params[i].ElementType==ElementType.R4)E(Conv_R4);
     if(xy.MethodSig.Params[i].ElementType==ElementType.R8)E(Conv_R8);
   }
   var still=Instruction.Create(Nop);
   L(state);E(Conv_U4);Old();E(Conv_U4);Jump(Beq,still);
   L(api);L(win);Axis(0);Axis(1);il.Add(Instruction.Create(Newobj,xy));I(mouse);DefaultArgs(move,3);C(move);il.Add(still);
   for(int i=0;i<6;i++){
     var next=Instruction.Create(Nop);var up=Instruction.Create(Nop);
     void Mask(){I(32+i);E(Shr_Un);E(Conv_I4);I(1);E(And);}
     L(state);Old();E(Xor);Mask();Jump(Brfalse,next);
     L(state);Mask();Jump(Brfalse,up);
     void Send(bool down){
       L(api);
       if(i<2){var fn=down?press:release;L(win);I(i==0?left:right);I(mouse);DefaultArgs(fn,3);C(fn);}
       else{var fn=Fn(injector,down?"KeyDown":"KeyUp",2);
         I(EnumVal(T("PhysicalKey"),new[]{"Escape","PageUp","PageDown","Space"}[i-2]));
         DefaultArgs(fn,1);C(fn);}
     }
     Send(true);Jump(Br,next);il.Add(up);Send(false);il.Add(next);
   }
   L(state);il.Add(Instruction.Create(Stsfld,old));il.Add(end);
   drain.Body.Instructions.Insert(0,Instruction.Create(Ldarg_0));drain.Body.Instructions.Insert(1,Instruction.Create(Call,run));
   Console.WriteLine("Alpha084 inserted pointer and key dispatch before "+drain.FullName);
 }
 static void Cursor(ModuleDefMD m,string root){
   using var u=ModuleDefMD.Load(Path.Combine(root,"UnityStubs.dll"));
   TypeDef U(string n)=>u.GetTypes().Single(t=>t.FullName=="UnityEngine."+n);
   var gui=U("GUI");var evt=U("Event");var rect=U("Rect");var vec=U("Vector2");
   var draw=gui.Methods.FirstOrDefault(x=>x.IsStatic&&x.Name=="DrawTexture"&&x.MethodSig.Params.Count==2&&x.MethodSig.Params[0].FullName=="UnityEngine.Rect"&&x.MethodSig.Params[1].FullName=="UnityEngine.Texture");
   Check(draw!=null,"Need GUI.DrawTexture(Rect,Texture). Available: "+string.Join(" | ",gui.Methods.Where(f=>f.Name=="DrawTexture").Select(f=>f.FullName)));
   var ctor=rect.Methods.Single(x=>x.IsInstanceConstructor&&x.MethodSig.Params.Count==4&&x.MethodSig.Params.All(p=>p.ElementType==ElementType.R4));
   var origin=Fn(evt,"get_mousePosition",0);
   Check(origin.ReturnType.FullName==vec.FullName,"Unexpected GUI coordinates");
   var hook=m.GetTypes().Where(t=>t.FullName=="Verse.Root"||t.FullName=="Verse.Root_Entry").SelectMany(t=>t.Methods)
      .Where(x=>x.Name=="OnGUI"&&x.HasBody&&x.ReturnType.ElementType==ElementType.Void&&x.MethodSig.Params.Count==0)
      .OrderByDescending(x=>x.DeclaringType.FullName=="Verse.Root").FirstOrDefault();
   Check(hook!=null,"Root.OnGUI absent");
   Console.WriteLine("Pointer overlay "+hook.FullName);
   var importer=new Importer(m,ImporterOptions.TryToUseTypeDefs);
   var type=new TypeDefUser("WaylithCompatibility","Control84",m.CorLibTypes.Object.TypeDefOrRef){Attributes=TypeAttributes.Abstract|TypeAttributes.Sealed};
   m.Types.Add(type);
   var fn=new MethodDefUser("Pointer",MethodSig.CreateStatic(m.CorLibTypes.Void),MethodAttributes.Assembly|MethodAttributes.Static);
   type.Methods.Add(fn);var body=fn.Body=new CilBody{InitLocals=true};
   var point=new Local(importer.Import(vec.ToTypeSig()));body.Variables.Add(point);
   var color=new Local(importer.Import(U("Color").ToTypeSig()));body.Variables.Add(color);
   var a=body.Instructions;var end=Instruction.Create(Ret);
   void Invoke(MethodDef callee)=>a.Add(Instruction.Create(callee.IsStatic?Call:Callvirt,importer.Import(callee)));
   void F(float val)=>a.Add(Instruction.Create(Ldc_R4,val));
   void Coord(string field,float offset){
      a.Add(Instruction.Create(Ldloca,point));a.Add(Instruction.Create(Ldfld,importer.Import(vec.Fields.Single(x=>x.Name==field))));
      F(offset);a.Add(Instruction.Create(Add));
   }
   void Bar(float dx,float dy,float width,float height){
     Coord("x",dx);Coord("y",dy);F(width);F(height);a.Add(Instruction.Create(Newobj,importer.Import(ctor)));
     Invoke(Fn(U("Texture2D"),"get_whiteTexture",0));Invoke(draw);
   }
   var current=Fn(evt,"get_current",0);
   Invoke(current);a.Add(Instruction.Create(Brfalse,end));Invoke(current);Invoke(Fn(evt,"get_type",0));
   a.Add(Instruction.CreateLdcI4(EnumVal(U("EventType"),"Repaint")));a.Add(Instruction.Create(Bne_Un,end));
   Invoke(current);Invoke(origin);a.Add(Instruction.Create(Stloc,point));
   Invoke(Fn(gui,"get_color",0));a.Add(Instruction.Create(Stloc,color));
   var set=Fn(gui,"set_color",1);
   Invoke(Fn(U("Color"),"get_black",0));Invoke(set);Bar(-8,-2,17,5);Bar(-2,-8,5,17);
   Invoke(Fn(U("Color"),"get_white",0));Invoke(set);Bar(-7,0,15,1);Bar(0,-7,1,15);
   a.Add(Instruction.Create(Ldloc,color));Invoke(set);a.Add(end);
   var code=hook.Body.Instructions;
   foreach(var ret in code.Where(i=>i.OpCode==Ret).ToArray()){
      ret.OpCode=Call;ret.Operand=fn;code.Insert(code.IndexOf(ret)+1,Instruction.Create(Ret));
   }
   hook.Body.SimplifyBranches();hook.Body.OptimizeBranches();
 }
 static int Main(string[] args){
 try{
   bool test=args.Length==3&&args[2]=="--test";
   if(args.Length<2)throw new Exception("Update84 input output");
   var root=args[0];var dest=Path.GetFullPath(args[1]);var lines=File.ReadAllLines(Path.Combine(root,"assemblies.sha256"));
   var files=new Dictionary<string,byte[]>();
   foreach(string name in new[]{"Waylith.Windowing.dll","Assembly-CSharp.dll"}){
     if(name=="Assembly-CSharp.dll"&&!File.Exists(Path.Combine(root,name))){Console.WriteLine("No cursor assembly supplied");continue;}
     var bytes=File.ReadAllBytes(Path.Combine(root,name));
     int row=Enumerable.Range(0,lines.Length).Single(i=>lines[i].EndsWith(" "+name,StringComparison.Ordinal));
     var parts=lines[row].Split(' ',StringSplitOptions.RemoveEmptyEntries);
     Check(parts.Length==4&&parts[0].Equals(Hash(bytes),StringComparison.OrdinalIgnoreCase)&&parts[1]==bytes.Length.ToString(),"Use the current SD copy of "+name+" and matching manifest");
     using var m=ModuleDefMD.Load(bytes);
     Check(m.IsILOnly&&!m.IsStrongNameSigned&&m.Assembly.Name.String+".dll"==name&&!m.GetTypes().Any(t=>t.Name=="Control84"),"Unexpected or already patched "+name);
     var tokens=m.GetTypes().SelectMany(t=>t.Methods).ToDictionary(t=>t.MDToken.Raw,t=>t.FullName);
     if(name=="Waylith.Windowing.dll")Window(m,test);else Cursor(m,root);
     var opts=new ModuleWriterOptions(m);opts.MetadataOptions.Flags|=MetadataFlags.PreserveAll;
     using var buf=new MemoryStream();m.Write(buf,opts);var data=buf.ToArray();
     using var check=ModuleDefMD.Load(data);
     foreach(var kv in tokens)Check((check.ResolveToken(kv.Key) as MethodDef)?.FullName==kv.Value,"Token changed "+kv.Value);
     var count=check.GetTypes().Sum(t=>t.Methods.Count);
     lines[row]=$"{Hash(data)} {data.Length} {count} {name}";files.Add(name,data);
   }
   Check(!Directory.Exists(dest)&&!File.Exists(dest),"Choose a fresh output folder");
   string tmp=dest+".tmp-"+Guid.NewGuid().ToString("N");Directory.CreateDirectory(tmp);
   try{foreach(var kv in files)File.WriteAllBytes(Path.Combine(tmp,kv.Key),kv.Value);
     File.WriteAllLines(Path.Combine(tmp,"assemblies.sha256"),lines);Directory.Move(tmp,dest);
   }finally{if(Directory.Exists(tmp))Directory.Delete(tmp,true);}
   Console.WriteLine("Alpha084 staged "+files.Count+" assemblies in "+dest);return 0;
 }catch(Exception e){Console.Error.WriteLine("Alpha084 stopped: "+e);return 1;}
 }
}