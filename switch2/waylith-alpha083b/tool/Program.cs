// SPDX-License-Identifier: GPL-3.0-or-later
using dnlib.DotNet;
using dnlib.DotNet.Emit;
using dnlib.DotNet.Writer;
using System.Security.Cryptography;
static void Check(bool ok,string msg){if(!ok)throw new InvalidDataException(msg);}
static string Hash(byte[] b)=>Convert.ToHexString(SHA256.HashData(b)).ToLowerInvariant();
try{
 Check(args.Length==3,"Usage: Update83 <SD input folder> <new output> <Linux game directory>");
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
 const string diag=game+"Alpha083b.log";
 var originalPath=Path.Combine(args[2],file);
 using var original=File.Exists(originalPath)?ModuleDefMD.Load(originalPath):null;
 var methods=m.GetTypes().SelectMany(t=>t.Methods).Where(x=>x.HasBody).ToArray();
 var refs=methods.Where(x=>x.Name=="get_LastInstalledExpansion"||x.Name=="get_BackgroundImageExpansion"||
 (x.DeclaringType.FullName=="Verse.ModLister"&&(x.Name=="RebuildModList"||x.Name=="RecacheExpansionsInstalled"||x.Name=="get_AllExpansions"))).ToArray();
 Check(refs.Length>=2&&refs.Any(x=>x.Name=="get_LastInstalledExpansion"),"Missing expansion accessors");
 Check(!m.GetTypes().Any(t=>t.FullName=="WaylithCompatibility.Trace83"||t.FullName=="WaylithCompatibility.Trace82"),"Already instrumented");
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
 var trace=new TypeDefUser("WaylithCompatibility","Trace83",m.CorLibTypes.Object.TypeDefOrRef){Attributes=TypeAttributes.Sealed|TypeAttributes.Abstract};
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
     var yes=Instruction.Create(OpCodes.Ldstr,"Alpha083b XML visible\n");
     var write=Instruction.Create(OpCodes.Call,append);
     a.Add(Instruction.Create(OpCodes.Brtrue,yes));a.Add(Instruction.Create(OpCodes.Ldstr,"Alpha083b XML not visible\n"));
     a.Add(Instruction.Create(OpCodes.Br,write));a.Add(yes);a.Add(write);
   }else{
     a.Add(Instruction.Create(OpCodes.Ldstr,message+"\n"));a.Add(Instruction.Create(OpCodes.Call,append));
   }
   a.Add(Instruction.Create(OpCodes.Leave,end));var handler=Instruction.Create(OpCodes.Pop);
   a.Add(handler);a.Add(Instruction.Create(OpCodes.Leave,end));a.Add(end);
   fn.Body.ExceptionHandlers.Add(new ExceptionHandler(ExceptionHandlerType.Catch){TryStart=start,TryEnd=handler,HandlerStart=handler,HandlerEnd=end,CatchType=exception});
   return fn;
 }

 MethodDef Signal(string name){
   var fn=new MethodDefUser("Alpha083b_"+name,MethodSig.CreateStatic(m.CorLibTypes.Void),MethodAttributes.Static|MethodAttributes.Assembly);
   fn.ImplAttributes=MethodImplAttributes.NoInlining;
   fn.Body=new CilBody();fn.Body.Instructions.Add(Instruction.Create(OpCodes.Ret));trace.Methods.Add(fn);return fn;
 }
 var visible=Marker("",true);
 var vis=visible.Body.Instructions;
 var yes=vis.Single(i=>i.Operand as string=="Alpha083b XML visible\n");
 var no=vis.Single(i=>i.Operand as string=="Alpha083b XML not visible\n");
 vis.Insert(vis.IndexOf(yes)+1,Instruction.Create(OpCodes.Call,Signal("XmlVisible")));
 vis.Insert(vis.IndexOf(no)+1,Instruction.Create(OpCodes.Call,Signal("XmlMissing")));
 var normalize=new MethodDefUser("Alpha083b_ContentPath",MethodSig.CreateStatic(str,str),MethodAttributes.Static|MethodAttributes.Assembly);
 normalize.Body=new CilBody();trace.Methods.Add(normalize);
 var ops=normalize.Body.Instructions;
 var sc=new TypeRefUser(m,"System","StringComparison",scope);
 var starts=new MemberRefUser(m,"StartsWith",MethodSig.CreateInstance(m.CorLibTypes.Boolean,str,new ValueTypeSig(sc)),str.TypeDefOrRef);
 var sub=new MemberRefUser(m,"Substring",MethodSig.CreateInstance(str,m.CorLibTypes.Int32),str.TypeDefOrRef);
 var cat=new MemberRefUser(m,"Concat",MethodSig.CreateStatic(str,str,str),str.TypeDefOrRef);
 var keep=Instruction.Create(OpCodes.Ldarg_0);
 var moved=Signal("DataRedirected");
 ops.Add(Instruction.Create(OpCodes.Ldarg_0));ops.Add(Instruction.Create(OpCodes.Brfalse,keep));
 foreach(string prefix in new[]{"/switch/Data/","sdmc:/switch/Data/"}){
   var next=Instruction.Create(OpCodes.Nop);
   ops.Add(Instruction.Create(OpCodes.Ldarg_0));ops.Add(Instruction.Create(OpCodes.Ldstr,prefix));
   ops.Add(Instruction.CreateLdcI4(4));ops.Add(Instruction.Create(OpCodes.Callvirt,starts));ops.Add(Instruction.Create(OpCodes.Brfalse,next));
   ops.Add(Instruction.Create(OpCodes.Call,moved));
   ops.Add(Instruction.Create(OpCodes.Ldstr,(prefix.StartsWith("sdmc:")?"sdmc:":"")+game+"Data/"));
   ops.Add(Instruction.Create(OpCodes.Ldarg_0));ops.Add(Instruction.CreateLdcI4(prefix.Length));
   ops.Add(Instruction.Create(OpCodes.Callvirt,sub));ops.Add(Instruction.Create(OpCodes.Call,cat));ops.Add(Instruction.Create(OpCodes.Ret));ops.Add(next);
 }
 ops.Add(keep);ops.Add(Instruction.Create(OpCodes.Ret));
 int paths=0,guards=0;
 var skip=Signal("SkippedNullBackground");
 var background=refs.Single(x=>x.Name=="get_BackgroundImageExpansion"&&x.IsStatic&&x.MethodSig.Params.Count==0&&x.ReturnType.ElementType==ElementType.Class);
 foreach(var x in methods){
   var il=x.Body.Instructions;
   bool content=x.DeclaringType.FullName=="Verse.GenFilePaths"&&x.Name=="ContentPath"&&x.ReturnType.ElementType==ElementType.String;
   bool consumer=il.Any(i=>i.Operand is IMethod f&&f.FullName==background.FullName);
   if(!content&&!consumer)continue;
   report.Add("Inspect "+x.FullName);
   foreach(var i in il)report.Add(i.OpCode+" "+(i.Operand is IMethod or IField?i.Operand.ToString():""));
   if(content){
     foreach(var r in il.Where(i=>i.OpCode==OpCodes.Ret).ToArray()){
       r.OpCode=OpCodes.Call;r.Operand=normalize;il.Insert(il.IndexOf(r)+1,Instruction.Create(OpCodes.Ret));paths++;
     }
   }
   bool Is(Instruction i,string name)=>i.Operand is IMethod f&&f.Name==name;
   void Before(Instruction target,params Instruction[] add){
      int j=il.IndexOf(target);foreach(var ins in add)il.Insert(j++,ins);
   }
   if(consumer&&x.DeclaringType.FullName=="RimWorld.MainMenuDrawer"&&x.Name=="Init"){
      Check(x.Body.ExceptionHandlers.Count==0,"Unexpected menu handlers");
      var fade=il.Single(i=>Is(i,"SetupExpansionFadeData"));
      var resume=il[il.IndexOf(fade)+1];
      var images=il.Where(i=>Is(i,"get_BackgroundImage")&&i.OpCode==OpCodes.Callvirt).ToArray();
      Check(images.Length==2,"Unexpected image paths");
      var random=il.Single(i=>Is(i,"RandomElement"));
      var any=(MethodSpec)il.First(i=>Is(i,"Any")&&i.Operand is MethodSpec).Operand;
      var test=new MethodSpecUser(any.Method,new GenericInstMethodSig(background.ReturnType));
      Check(Is(il[il.IndexOf(random)-1],"Where"),"Unexpected random source");
      foreach(var target in images.Append(random)){
         int pos=il.IndexOf(target);
         if(target!=random)Check((Is(il[pos-1],"RandomElement")||Is(il[pos-1],"get_BackgroundImageExpansion"))&&
           il[pos+1].OpCode==OpCodes.Stfld&&il[pos+1].Operand is IField f&&f.Name=="overrideBGImage","Unexpected image consumer");
         var code=new List<Instruction>{Instruction.Create(OpCodes.Dup)};
         if(target==random)code.Add(Instruction.Create(OpCodes.Call,test));
         code.AddRange(new[]{Instruction.Create(OpCodes.Brtrue,target),Instruction.Create(OpCodes.Pop),Instruction.Create(OpCodes.Pop),
           Instruction.Create(OpCodes.Call,skip),Instruction.Create(OpCodes.Br,resume)});
         Before(target,code.ToArray());
      }
      guards++;report.Add("Guarded fixed and random menu backgrounds");
   }
   if(consumer&&x.DeclaringType.FullName=="RimWorld.Dialog_Options"&&x.Name=="DoUIOptions"){
      var site=il.Single(i=>Is(i,"get_BackgroundImageExpansion"));int pos=il.IndexOf(site);
      var label=il[pos+1];
      Check(Is(label,"get_LabelCap")&&(il[pos-1].OpCode==OpCodes.Brtrue||il[pos-1].OpCode==OpCodes.Brtrue_S)&&il[pos-1].Operand is Instruction,"Unexpected option label");
      var fallback=(Instruction)il[pos-1].Operand;
      Before(label,Instruction.Create(OpCodes.Dup),Instruction.Create(OpCodes.Brtrue,label),Instruction.Create(OpCodes.Pop),Instruction.Create(OpCodes.Br,fallback));
      guards++;report.Add("Guarded options label");
   }
   x.Body.SimplifyBranches();x.Body.OptimizeBranches();
 }
 Check(guards==2,"Expected both menu and options guards");
 Console.WriteLine($"Content path exits {paths}, guarded background routines {guards}");
 var created=Signal("ExpansionConstructed");
 foreach(var x in methods.Where(x=>x.DeclaringType.FullName=="RimWorld.ExpansionDef"&&x.IsInstanceConstructor))
   x.Body.Instructions.Insert(0,Instruction.Create(OpCodes.Call,created));
 
 var zero=Signal("ExpansionDatabaseEmpty");
 var nonzero=Signal("ExpansionDatabasePopulated");
 foreach(var x in refs){
   var b=x.Body;var il=b.Instructions;
   if(x.Name=="get_AllExpansions"){
     foreach(var site in il.Where(i=>i.Operand is IMethod f&&f.Name=="get_AllDefsListForReading"&&f.MethodSig.RetType.FullName.StartsWith("System.Collections.Generic.List`1")).ToArray()){
       var list=new TypeSpecUser(x.ReturnType);
       var countRef=new MemberRefUser(m,"get_Count",MethodSig.CreateInstance(m.CorLibTypes.Int32),list);
       var populated=Instruction.Create(OpCodes.Call,nonzero);var after=Instruction.Create(OpCodes.Nop);
       int pos=il.IndexOf(site);
       foreach(var ins in new[]{Instruction.Create(OpCodes.Dup),Instruction.Create(OpCodes.Callvirt,countRef),Instruction.Create(OpCodes.Brtrue,populated),Instruction.Create(OpCodes.Call,zero),Instruction.Create(OpCodes.Br,after),populated,after})il.Insert(++pos,ins);
     }
   }
   var done=Signal(x.Name.String+"_Returned");
   bool obj=x.ReturnType.ElementType==ElementType.Class;
   var empty=obj?Signal(x.Name.String+"_Null"):null;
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
   il.Insert(0,Instruction.Create(OpCodes.Call,Signal(x.Name.String+"_Entered")));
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
    File.WriteAllLines(Path.Combine(temp,"Report83.txt"),report);Directory.Move(temp,dest);
 }finally{if(Directory.Exists(temp))Directory.Delete(temp,true);}
 Console.WriteLine("Alpha083b verified expansion probes and method tokens in "+dest);
 return 0;
}catch(Exception e){Console.Error.WriteLine("Alpha083b stopped: "+e.Message);return 1;}