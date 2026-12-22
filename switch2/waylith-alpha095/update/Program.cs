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
 static void Patch(ModuleDefMD m){
   var host=Control(m);
   var run=Fn(host,"Dispatch",1);
   var body=run.Body;
   body.SimplifyMacros(run.Parameters);body.SimplifyBranches();
   var il=body.Instructions;
   var api=body.Variables.Single(v=>v.Type.FullName=="Waylith.Windowing.IInputInjector");
   var state=body.Variables.Single(v=>v.Type.ElementType==ElementType.U8);
   var prior=host.Fields.Single(f=>f.Name=="Previous");
   var key=m.GetTypes().Single(t=>t.FullName=="Waylith.Windowing.PhysicalKey");
   var inj=m.GetTypes().Single(t=>t.FullName==api.Type.FullName);
   var down=Fn(inj,"KeyDown",2);var up=Fn(inj,"KeyUp",2);
   var nil=new Local(down.MethodSig.Params[1]);body.Variables.Add(nil);
   Check(up.MethodSig.Params[1].FullName==nil.Type.FullName && body.InitLocals,"Unexpected key signature");
   int at=il.IndexOf(il.Single(i=>i.OpCode==Stloc&&i.Operand==state))+1;
   void Emit(Instruction i)=>il.Insert(at++,i);
   void Key(int bit,string aliases){
     var names=aliases.Split('|');
     var field=key.Fields.FirstOrDefault(f=>f.HasConstant&&names.Contains(f.Name.String,StringComparer.OrdinalIgnoreCase));
     if(field==null){Console.WriteLine("Unavailable key "+aliases);return;}
     int value=Convert.ToInt32(field.Constant.Value);
     var end=Instruction.Create(Nop);var release=Instruction.Create(Nop);
     void Mask(){Emit(Instruction.Create(Ldc_I8,unchecked((long)(1UL<<bit))));Emit(Instruction.Create(And));}
     void Send(MethodDef method){
       Emit(Instruction.Create(Ldloc,api));Emit(Instruction.CreateLdcI4(value));
       Emit(Instruction.Create(Ldloc,nil));Emit(Instruction.Create(Callvirt,method));
     }
     Emit(Instruction.Create(Ldloc,state));Emit(Instruction.Create(Ldsfld,prior));Emit(Instruction.Create(Xor));Mask();
     Emit(Instruction.Create(Brfalse,end));Emit(Instruction.Create(Ldloc,state));Mask();
     Emit(Instruction.Create(Brfalse,release));Send(down);Emit(Instruction.Create(Br,end));
     Emit(release);Send(up);Emit(end);
   }
   string[] keys={"ShiftLeft|LeftShift|LShift","W|KeyW","S|KeyS","A|KeyA","D|KeyD","Q|KeyQ","E|KeyE","Tab","R|KeyR","Comma","Period|Dot","Digit1|D1|Number1|Key1|Alpha1","Digit2|D2|Number2|Key2|Alpha2","Digit3|D3|Number3|Key3|Alpha3","F1","F2","F3","F4","F5","F6","F7","F8","F9","F10","F11"};
   for(int i=0;i<keys.Length;i++)Key(i<10?38+i:39+i,keys[i]);
   Check(il.Count(i=>i.Operand==down)>=9,"Unsupported key layout "+string.Join(",",key.Fields.Select(x=>x.Name.String)));
   body.OptimizeMacros();body.OptimizeBranches();
 }
 static int Main(string[] args){
 try{
   Check(args.Length==2,"Update95 Alpha086-output fresh-output");
   var root=args[0];var dest=Path.GetFullPath(args[1]);var lines=File.ReadAllLines(Path.Combine(root,"assemblies.sha256"));
   var files=new Dictionary<string,byte[]>();
   foreach(string name in new[]{"Waylith.Windowing.dll","Assembly-CSharp.dll"}){
     var bytes=File.ReadAllBytes(Path.Combine(root,name));
     int row=Enumerable.Range(0,lines.Length).Single(i=>lines[i].EndsWith(" "+name,StringComparison.Ordinal));
     var parts=lines[row].Split(' ',StringSplitOptions.RemoveEmptyEntries);
     Check(parts.Length==4&&parts[0].Equals(Hash(bytes),StringComparison.OrdinalIgnoreCase)&&parts[1]==bytes.Length.ToString(),"Use the current SD copy of "+name+" and matching manifest");
     using var m=ModuleDefMD.Load(bytes);
     Check(m.IsILOnly&&!m.IsStrongNameSigned&&m.Assembly.Name.String+".dll"==name&&Control(m).Fields.Any(f=>f.Name=="Popup86")&&!Control(m).Fields.Any(f=>f.Name=="Pad95"),"Unexpected or already patched "+name);
     var tokens=m.GetTypes().SelectMany(t=>t.Methods).ToDictionary(t=>t.MDToken.Raw,t=>t.FullName);
     if(name!="Waylith.Windowing.dll")continue;
     Patch(m);
     Control(m).Fields.Add(new FieldDefUser("Pad95",new FieldSig(m.CorLibTypes.Boolean),FieldAttributes.Static|FieldAttributes.Private));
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
   Console.WriteLine("Alpha095 staged "+files.Count+" assemblies in "+dest);return 0;
 }catch(Exception e){Console.Error.WriteLine("Alpha095 stopped: "+e);return 1;}
 }
}