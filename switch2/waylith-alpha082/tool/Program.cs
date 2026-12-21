// SPDX-License-Identifier: GPL-3.0-or-later
using dnlib.DotNet;
using dnlib.DotNet.Emit;
using dnlib.DotNet.Writer;
using System.Security.Cryptography;
static void Check(bool ok,string msg){if(!ok)throw new InvalidDataException(msg);}
static string Hash(byte[] b)=>Convert.ToHexString(SHA256.HashData(b)).ToLowerInvariant();
try{
 Check(args.Length==3,"Usage: Update82 <SD input folder> <new output> <Linux game directory>");
 var root=Path.GetFullPath(args[0]);var dest=Path.GetFullPath(args[1]);
 const string file="Assembly-CSharp.dll";
 var bytes=File.ReadAllBytes(Path.Combine(root,file));
 using var m=ModuleDefMD.Load(bytes);
 Check(m.Assembly.Name=="Assembly-CSharp" && m.IsILOnly && !m.IsStrongNameSigned,"Expected unsigned Assembly-CSharp IL");
 var lines=File.ReadAllLines(Path.Combine(root,"assemblies.sha256"));
 int Verify(string name,byte[] data){
    int index=Enumerable.Range(0,lines.Length).Single(i=>lines[i].EndsWith(" "+name,StringComparison.Ordinal));
    var parts=lines[index].Split(' ',StringSplitOptions.RemoveEmptyEntries);
    Check(parts.Length==4&&parts[0].Equals(Hash(data),StringComparison.OrdinalIgnoreCase)&&parts[1]==data.Length.ToString(),"Manifest mismatch for "+name);
    return index;
 }


 int row=Verify(file,bytes);
 const string xml="ExpansionDefs.xml";
 var source=Path.Combine(args[2],"Data/Core/Defs/Misc/ExpansionDefs",xml);
 var sd=Path.Combine(root,xml);
 if(File.Exists(sd)||File.Exists(source)){
   var raw=File.ReadAllBytes(File.Exists(sd)?sd:source);
   Console.WriteLine("XML inspected: "+(File.Exists(sd)?sd:source));
   if(File.Exists(sd)&&File.Exists(source)) Console.WriteLine("SD matches Linux XML: "+raw.SequenceEqual(File.ReadAllBytes(source)));
   try{
     using var reader=System.Xml.XmlReader.Create(new MemoryStream(raw),new System.Xml.XmlReaderSettings{DtdProcessing=System.Xml.DtdProcessing.Prohibit,XmlResolver=null});
     var doc=System.Xml.Linq.XDocument.Load(reader);
     var defs=doc.Root.Elements().Where(x=>x.Name.LocalName.Split('.').Last()=="ExpansionDef").ToArray();
     Console.WriteLine("Expansion nodes: "+defs.Length+" names: "+string.Join(", ",defs.Select(x=>x.Element("defName")?.Value??"(unnamed)")));
   }catch(System.Xml.XmlException e){Console.WriteLine("Invalid expansion XML: "+e.Message);}
 }else Console.WriteLine("Expansion XML unavailable for comparison");

 const string game="/switch/waylith-alpha030-game/";
 const string diag=game+"Alpha082.log";
 var originalPath=Path.Combine(args[2],file);
 using var original=File.Exists(originalPath)?ModuleDefMD.Load(originalPath):null;
 var methods=m.GetTypes().SelectMany(t=>t.Methods).Where(x=>x.HasBody).ToArray();
 var refs=methods.Where(x=>x.Name=="get_LastInstalledExpansion"||x.Name=="get_BackgroundImageExpansion"||
 (x.DeclaringType.FullName=="Verse.ModLister"&&(x.Name=="RebuildModList"||x.Name=="RecacheExpansionsInstalled"||x.Name=="get_AllExpansions"))).ToArray();
 Check(refs.Length>=2&&refs.Any(x=>x.Name=="get_LastInstalledExpansion"),"Missing expansion accessors");
 Check(!m.GetTypes().Any(t=>t.FullName=="WaylithCompatibility.Trace82"),"Already instrumented");
 var report=new List<string>();
 foreach(var x in refs){
   Console.WriteLine("Trace "+x.FullName);
   report.Add(x.FullName);
   var old=original?.GetTypes().FirstOrDefault(t=>t.FullName==x.DeclaringType.FullName)?.Methods.FirstOrDefault(y=>y.FullName==x.FullName);
   string[] Calls(MethodDef f)=>f.Body.Instructions.Where(i=>i.Operand is IMethod).Select(i=>((IMethod)i.Operand).FullName).ToArray();
   if(old?.HasBody==true)foreach(var removed in Calls(old).Except(Calls(x))){
     report.Add("Original call absent: "+removed);Console.WriteLine(report.Last());
   }
   foreach(var i in x.Body.Instructions){
     if(i.Operand is IMethod callee)report.Add(i.OpCode+" "+callee.FullName);
     else if(i.Operand is IField fld)report.Add(i.OpCode+" "+fld.FullName);
     else if(i.OpCode==OpCodes.Ldstr&&((string)i.Operand).Contains("Expansion",StringComparison.OrdinalIgnoreCase))report.Add("Expansion literal "+i.Operand);
   }
 }
 foreach(var x in methods)
   foreach(var i in x.Body.Instructions.Where(i=>i.OpCode==OpCodes.Ldstr&&((string)i.Operand).Contains("ExpansionDefs",StringComparison.OrdinalIgnoreCase)))
     report.Add("XML reference "+x.FullName+" "+i.Operand);
 foreach(var z in Directory.GetFiles(root,"pages.*.zip")){
   try{using var zip=System.IO.Compression.ZipFile.OpenRead(z);Console.WriteLine("Cache directory entries "+zip.Entries.Count);}
   catch(InvalidDataException){Console.WriteLine("Unreadable cache directory: "+Path.GetFileName(z));}
 }
 var trace=new TypeDefUser("WaylithCompatibility","Trace82",m.CorLibTypes.Object.TypeDefOrRef){Attributes=TypeAttributes.Sealed|TypeAttributes.Abstract};
 m.Types.Add(trace);
 var scope=m.GetAssemblyRefs().FirstOrDefault(a=>a.Name=="System.Runtime")??m.CorLibTypes.AssemblyRef;
 var io=new TypeRefUser(m,"System.IO","File",scope);
 var str=m.CorLibTypes.String;
 var append=new MemberRefUser(m,"AppendAllText",MethodSig.CreateStatic(m.CorLibTypes.Void,str,str),io);
 var exists=new MemberRefUser(m,"Exists",MethodSig.CreateStatic(m.CorLibTypes.Boolean,str),io);
 var exception=new TypeRefUser(m,"System","Exception",scope);
 int seq=0;
 MethodDef Marker(string message,bool xmlCheck=false){
   string id="M"+seq++;
   var flag=new FieldDefUser(id+"Seen",new FieldSig(m.CorLibTypes.Boolean),FieldAttributes.Static|FieldAttributes.Private);
   trace.Fields.Add(flag);
   var fn=new MethodDefUser(id,MethodSig.CreateStatic(m.CorLibTypes.Void),MethodAttributes.Static|MethodAttributes.Assembly);
   trace.Methods.Add(fn);fn.Body=new CilBody();
   var a=fn.Body.Instructions;
   var end=Instruction.Create(OpCodes.Ret);
   a.Add(Instruction.Create(OpCodes.Ldsfld,flag));a.Add(Instruction.Create(OpCodes.Brtrue,end));
   a.Add(Instruction.CreateLdcI4(1));a.Add(Instruction.Create(OpCodes.Stsfld,flag));
   var start=Instruction.Create(OpCodes.Ldstr,diag);a.Add(start);
   if(xmlCheck){
     a.Add(Instruction.Create(OpCodes.Ldstr,game+"Data/Core/Defs/Misc/ExpansionDefs/ExpansionDefs.xml"));
     a.Add(Instruction.Create(OpCodes.Call,exists));
     var yes=Instruction.Create(OpCodes.Ldstr,"Alpha082 XML visible\n");
     var write=Instruction.Create(OpCodes.Call,append);
     a.Add(Instruction.Create(OpCodes.Brtrue,yes));a.Add(Instruction.Create(OpCodes.Ldstr,"Alpha082 XML not visible\n"));
     a.Add(Instruction.Create(OpCodes.Br,write));a.Add(yes);a.Add(write);
   }else{
     a.Add(Instruction.Create(OpCodes.Ldstr,message+"\n"));a.Add(Instruction.Create(OpCodes.Call,append));
   }
   a.Add(Instruction.Create(OpCodes.Leave,end));var handler=Instruction.Create(OpCodes.Pop);
   a.Add(handler);a.Add(Instruction.Create(OpCodes.Leave,end));a.Add(end);
   fn.Body.ExceptionHandlers.Add(new ExceptionHandler(ExceptionHandlerType.Catch){TryStart=start,TryEnd=handler,HandlerStart=handler,HandlerEnd=end,CatchType=exception});
   return fn;
 }

 var visible=Marker("",true);
 foreach(var x in refs){
   var b=x.Body;var il=b.Instructions;
   string label=x.DeclaringType.Name.String+"."+x.Name.String;
   var done=Marker(label+" returned");
   bool obj=x.ReturnType.ElementType==ElementType.Class;
   var empty=obj?Marker(label+" returned NULL"):null;
   foreach(var r in il.Where(i=>i.OpCode==OpCodes.Ret).ToArray()){
     int j=il.IndexOf(r);
     if(obj){
       r.OpCode=OpCodes.Dup;
       var good=Instruction.Create(OpCodes.Call,done);
       var ret=Instruction.Create(OpCodes.Ret);
       il.Insert(++j,Instruction.Create(OpCodes.Brtrue,good));
       il.Insert(++j,Instruction.Create(OpCodes.Call,empty));
       il.Insert(++j,Instruction.Create(OpCodes.Br,ret));
       il.Insert(++j,good);il.Insert(++j,ret);
     }else{
       r.OpCode=OpCodes.Call;r.Operand=done;il.Insert(++j,Instruction.Create(OpCodes.Ret));
     }
   }
   il.Insert(0,Instruction.Create(OpCodes.Call,Marker(label+" entered")));
   il.Insert(0,Instruction.Create(OpCodes.Call,visible));
   b.SimplifyBranches();b.OptimizeBranches();
 }
 var opts=new ModuleWriterOptions(m);opts.MetadataOptions.Flags|=MetadataFlags.PreserveAll;
 using var buffer=new MemoryStream();m.Write(buffer,opts);
 var patched=buffer.ToArray();
 using var check=ModuleDefMD.Load(patched);


 Check(check.GetTypes().Any(t=>t.FullName==trace.FullName),"Trace type missing");
 foreach(var method in m.GetTypes().Where(t=>t!=trace).SelectMany(t=>t.Methods))
    Check((check.ResolveToken(method.MDToken.Raw) as MethodDef)?.FullName==method.FullName,"Method token changed "+method.FullName);
 var count=check.GetTypes().Sum(x=>x.Methods.Count);
 lines[row]=$"{Hash(patched)} {patched.Length} {count} {file}";
 Check(!Directory.Exists(dest)&&!File.Exists(dest),"Choose a new output folder");
 string temp=dest+".tmp-"+Guid.NewGuid().ToString("N");
 Directory.CreateDirectory(temp);
 try{
    File.WriteAllBytes(Path.Combine(temp,file),patched);
    File.WriteAllLines(Path.Combine(temp,"assemblies.sha256"),lines);
    File.WriteAllLines(Path.Combine(temp,"Report82.txt"),report);Directory.Move(temp,dest);
 }finally{if(Directory.Exists(temp))Directory.Delete(temp,true);}
 Console.WriteLine("Alpha082 verified expansion probes and method tokens in "+dest);
 return 0;
}catch(Exception e){Console.Error.WriteLine("Alpha082 stopped: "+e.Message);return 1;}