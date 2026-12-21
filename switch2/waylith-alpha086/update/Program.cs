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
 static TypeDef Control(ModuleDefMD m)=>m.GetTypes().Single(t=>t.FullName=="WaylithCompatibility.Control84");
 static void Window(ModuleDefMD m,int[] manual,bool fixture){
   var host=Control(m);
   var poll=Fn(host,"Poll",0);
   Check(poll.ImplMap?.Name=="WaylithPoll84" && poll.ImplMap.Module.Name=="waylith_input84","Expected Alpha084 native import");
   var run=Fn(host,"Dispatch",1);
   var body=run.Body;
   body.SimplifyMacros(run.Parameters);
   body.SimplifyBranches();
   var il=body.Instructions;
   Check(il.Any(x=>x.Operand==(fixture?Fn(m.GetTypes().Single(t=>t.FullName=="Waylith.Windowing.Fake"),"Read",0):poll)),"Use unguarded Alpha084 output");
   var win=body.Variables.Single(v=>v.Type.FullName=="Waylith.Windowing.IWindow");
   var window=m.GetTypes().Single(t=>t.FullName==win.Type.FullName);
   var size=window.Methods.Where(x=>x.Name.String.StartsWith("get_")&&x.MethodSig.Params.Count==0
       &&x.ReturnType.FullName=="Waylith.Windowing.LogicalSize")
       .OrderBy(x=>Array.IndexOf(new[]{"get_LogicalSize","get_ClientSize","get_Size"},x.Name.String) switch { -1=>99,var n=>n })
       .FirstOrDefault(x=>x.Name=="get_LogicalSize"||x.Name=="get_ClientSize"||x.Name=="get_Size");
   Check(manual.Length==2||size!=null,"No known logical size getter. Supply verified logical width and height after the output path. IWindow: "+string.Join(" | ",window.Methods.Select(x=>x.FullName)));
   Console.WriteLine("Alpha086 pointer mapping via "+(manual.Length==2?string.Join("x",manual):size.FullName));
   var ctor=il.Single(x=>x.OpCode==Newobj&&x.Operand is IMethod f&&f.DeclaringType.FullName=="Waylith.Windowing.LogicalPosition");
   var xy=(IMethod)ctor.Operand;
   // Compare the entire sample so a stationary press/release also queues a move first.
   var equal=il.Single(x=>x.OpCode==Beq);
   var index=il.IndexOf(equal);
   Check(il[index-1].OpCode==Conv_U4&&il[index-3].OpCode==Conv_U4,"Unexpected sample comparison");
   il[index-1].OpCode=il[index-3].OpCode=Nop;
   var axes=il.Take(il.IndexOf(ctor)).Where(x=>x.OpCode==Conv_U2).ToArray();
   Check(axes.Length==2,"Unexpected coordinate decoder");
   for(int i=0;i<2;i++){
     int k=il.IndexOf(axes[i])+1;
     void Emit(Instruction x)=>il.Insert(k++,x);
     Emit(Instruction.Create(Conv_R8));
     if(manual.Length==2)Emit(Instruction.Create(Ldc_R8,(double)manual[i]));
     else{
       var t=m.GetTypes().Single(t=>t.FullName==size.ReturnType.FullName);
       var tmp=new Local(size.ReturnType);body.Variables.Add(tmp);
       Emit(Instruction.Create(Ldloc,win));Emit(Instruction.Create(Callvirt,size));
       Emit(Instruction.Create(Stloc,tmp));Emit(Instruction.Create(t.IsValueType?Ldloca:Ldloc,tmp));
       var member=i==0?"Width":"Height";
       var getter=t.Methods.SingleOrDefault(x=>x.Name=="get_"+member);
       if(getter!=null)Emit(Instruction.Create(Call,getter));
       else Emit(Instruction.Create(Ldfld,t.Fields.Single(x=>x.Name==member)));
       Emit(Instruction.Create(Conv_R8));
     }
     Emit(Instruction.Create(Ldc_R8,1d));Emit(Instruction.Create(Sub));
     Emit(Instruction.Create(Mul));Emit(Instruction.Create(Ldc_R8,i==0?1279d:719d));Emit(Instruction.Create(Div));
     if(xy.MethodSig.Params[i].ElementType==ElementType.I4)Emit(Instruction.Create(Conv_I4));
   }
   body.OptimizeMacros();body.OptimizeBranches();
 }
 static void Cursor(ModuleDefMD m){
   var pointer=Fn(Control(m),"Pointer",0);
   var window=m.GetTypes().Single(t=>t.FullName=="Verse.Window");
   var hook=window.Methods.Single(x=>x.Name=="InnerWindowOnGUI"&&x.HasBody&&x.ReturnType.ElementType==ElementType.Void);
   Console.WriteLine("Alpha086 popup repaint in "+hook.FullName);
   var code=hook.Body.Instructions;
   hook.Body.SimplifyBranches();
   Check(code.Any(x=>x.OpCode==Ret)&&!code.Any(x=>x.Operand==pointer),"Unexpected popup hook");
   // Event.mousePosition is local to the active GUI window. Keep the root overlay outside windows.
   foreach(var ret in code.Where(x=>x.OpCode==Ret).ToArray()){
     ret.OpCode=Call;ret.Operand=pointer;
     code.Insert(code.IndexOf(ret)+1,Instruction.Create(Ret));
   }
   hook.Body.OptimizeBranches();
 }
 static int Main(string[] args){
 try{
   bool fixture=args.Length==3&&args[2]=="--fixture";
   if(fixture)args=args[..2];
   Check(args.Length is 2 or 4,"Update86 Alpha084-output fresh-output [logical-width logical-height]");
   var manual=args.Skip(2).Select(int.Parse).ToArray();
   Check(manual.All(n=>n>=2&&n<=32768),"Invalid logical dimensions");
   var root=args[0];var dest=Path.GetFullPath(args[1]);var lines=File.ReadAllLines(Path.Combine(root,"assemblies.sha256"));
   var files=new Dictionary<string,byte[]>();
   foreach(string name in new[]{"Waylith.Windowing.dll","Assembly-CSharp.dll"}){
     var bytes=File.ReadAllBytes(Path.Combine(root,name));
     int row=Enumerable.Range(0,lines.Length).Single(i=>lines[i].EndsWith(" "+name,StringComparison.Ordinal));
     var parts=lines[row].Split(' ',StringSplitOptions.RemoveEmptyEntries);
     Check(parts.Length==4&&parts[0].Equals(Hash(bytes),StringComparison.OrdinalIgnoreCase)&&parts[1]==bytes.Length.ToString(),"Use the current SD copy of "+name+" and matching manifest");
     using var m=ModuleDefMD.Load(bytes);
     Check(m.IsILOnly&&!m.IsStrongNameSigned&&m.Assembly.Name.String+".dll"==name&&!Control(m).Fields.Any(f=>f.Name=="Popup86"),"Unexpected or already patched "+name);
     var tokens=m.GetTypes().SelectMany(t=>t.Methods).ToDictionary(t=>t.MDToken.Raw,t=>t.FullName);
     if(name=="Waylith.Windowing.dll")Window(m,manual,fixture);else Cursor(m);
     Control(m).Fields.Add(new FieldDefUser("Popup86",new FieldSig(m.CorLibTypes.Boolean),FieldAttributes.Static|FieldAttributes.Private));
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
   Console.WriteLine("Alpha086 staged "+files.Count+" assemblies in "+dest);return 0;
 }catch(Exception e){Console.Error.WriteLine("Alpha086 stopped: "+e);return 1;}
 }
}