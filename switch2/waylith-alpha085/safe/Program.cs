// SPDX-License-Identifier: GPL-3.0-or-later
using dnlib.DotNet;
using dnlib.DotNet.Emit;
using dnlib.DotNet.Writer;
using System.Security.Cryptography;
using static dnlib.DotNet.Emit.OpCodes;
class Update {
 static void Check(bool ok,string s){if(!ok)throw new InvalidDataException(s);}
 static string Hash(byte[] data)=>Convert.ToHexString(SHA256.HashData(data)).ToLowerInvariant();
 static void Protect(ModuleDefMD m){
   var type=m.GetTypes().Single(x=>x.FullName=="WaylithCompatibility.Control84");
   var dispatch=type.Methods.Single(x=>x.Name=="Dispatch");
   var poll=type.Methods.Single(x=>x.Name=="Poll");
   Check(poll.IsStatic&&poll.MethodSig.Params.Count==0&&poll.ReturnType.ElementType==ElementType.U8&&poll.ImplMap?.Name=="WaylithPoll84"&&poll.ImplMap.Module.Name=="waylith_input84","Expected Alpha084 input");
   var call=dispatch.Body.Instructions.Single(i=>i.OpCode==Call&&i.Operand==poll);
   var helper=new TypeDefUser("WaylithCompatibility","Guard85",m.CorLibTypes.Object.TypeDefOrRef){Attributes=TypeAttributes.Sealed|TypeAttributes.Abstract};m.Types.Add(helper);
   var flag=new FieldDefUser("Disabled",new FieldSig(m.CorLibTypes.Boolean),FieldAttributes.Private|FieldAttributes.Static);helper.Fields.Add(flag);
   var fn=new MethodDefUser("PollGuard85",MethodSig.CreateStatic(m.CorLibTypes.UInt64),MethodAttributes.Static|MethodAttributes.Assembly);
   helper.Methods.Add(fn);fn.Body=new CilBody{InitLocals=true};var v=new Local(m.CorLibTypes.UInt64);fn.Body.Variables.Add(v);
   var il=fn.Body.Instructions;
   var start=Instruction.Create(Call,poll);var finish=Instruction.Create(Ldloc,v);
   var neutral=Instruction.Create(Ldc_I8,640L+(360L<<16));
   il.Add(Instruction.Create(Ldsfld,flag));il.Add(Instruction.Create(Brtrue,neutral));
   il.Add(start);il.Add(Instruction.Create(Stloc,v));il.Add(Instruction.Create(Leave,finish));
   var scope=m.GetAssemblyRefs().FirstOrDefault(a=>a.Name=="System.Runtime")??m.CorLibTypes.AssemblyRef;
   var first=Instruction.Create(Pop);var second=Instruction.Create(Pop);
   foreach(var handler in new[]{first,second}){
      il.Add(handler);il.Add(Instruction.CreateLdcI4(1));il.Add(Instruction.Create(Stsfld,flag));il.Add(Instruction.Create(Leave,neutral));
      fn.Body.ExceptionHandlers.Add(new ExceptionHandler(ExceptionHandlerType.Catch){
        TryStart=start,TryEnd=first,HandlerStart=handler,HandlerEnd=handler==first?second:neutral,
        CatchType=new TypeRefUser(m,"System",handler==first?"DllNotFoundException":"EntryPointNotFoundException",scope)});
   }
   il.Add(neutral);il.Add(Instruction.Create(Ret));il.Add(finish);il.Add(Instruction.Create(Ret));call.Operand=fn;
 }
 static int Main(string[] args){
 try{
   
   if(args.Length<2)throw new Exception("Update85 input output");
   var root=args[0];var dest=Path.GetFullPath(args[1]);var lines=File.ReadAllLines(Path.Combine(root,"assemblies.sha256"));
   var files=new Dictionary<string,byte[]>();
   foreach(string name in new[]{"Waylith.Windowing.dll"}){
     if(name=="Assembly-CSharp.dll"&&!File.Exists(Path.Combine(root,name))){Console.WriteLine("No cursor assembly supplied");continue;}
     var bytes=File.ReadAllBytes(Path.Combine(root,name));
     int row=Enumerable.Range(0,lines.Length).Single(i=>lines[i].EndsWith(" "+name,StringComparison.Ordinal));
     var parts=lines[row].Split(' ',StringSplitOptions.RemoveEmptyEntries);
     Check(parts.Length==4&&parts[0].Equals(Hash(bytes),StringComparison.OrdinalIgnoreCase)&&parts[1]==bytes.Length.ToString(),"Use the current SD copy of "+name+" and matching manifest");
     using var m=ModuleDefMD.Load(bytes);
     Check(m.IsILOnly&&!m.IsStrongNameSigned&&m.Assembly.Name.String+".dll"==name&&!m.GetTypes().Any(t=>t.Name=="Guard85"),"Unexpected or already patched "+name);
     var tokens=m.GetTypes().SelectMany(t=>t.Methods).ToDictionary(t=>t.MDToken.Raw,t=>t.FullName);
     Protect(m);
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
   Console.WriteLine("Alpha085 staged "+files.Count+" assemblies in "+dest);return 0;
 }catch(Exception e){Console.Error.WriteLine("Alpha085 stopped: "+e);return 1;}
 }
}