// SPDX-License-Identifier: GPL-3.0-or-later
using dnlib.DotNet;
using dnlib.DotNet.Emit;
using dnlib.DotNet.Writer;
using System.Security.Cryptography;
static void Check(bool ok,string msg){if(!ok)throw new InvalidDataException(msg);}
static string Hash(byte[] b)=>Convert.ToHexString(SHA256.HashData(b)).ToLowerInvariant();
try{
 bool test=args.Length==3 && args[0]=="--test";
 Check(args.Length==2||args.Length==3,"Usage: Update80 <input> <output> [Linux game directory]");
 var root=Path.GetFullPath(args[test?1:0]);var dest=Path.GetFullPath(args[test?2:1]);
 const string file="UnityStubs.dll";
 var bytes=File.ReadAllBytes(Path.Combine(root,file));
 using var m=ModuleDefMD.Load(bytes);
 Check(m.Assembly.Name=="UnityStubs" && m.IsILOnly && !m.IsStrongNameSigned,"Expected unsigned UnityStubs IL");
 var lines=test?Array.Empty<string>():File.ReadAllLines(Path.Combine(root,"assemblies.sha256"));
 int Verify(string name,byte[] data){
    int index=Enumerable.Range(0,lines.Length).Single(i=>lines[i].EndsWith(" "+name,StringComparison.Ordinal));
    var parts=lines[index].Split(' ',StringSplitOptions.RemoveEmptyEntries);
    Check(parts.Length==4&&parts[0].Equals(Hash(data),StringComparison.OrdinalIgnoreCase)&&parts[1]==data.Length.ToString(),"Manifest mismatch for "+name);
    return index;
 }

 int row=test?-1:Verify(file,bytes);
 var clip=m.GetTypes().Single(t=>t.FullName=="UnityEngine.AudioClip");
 var open=clip.Methods.Single(x=>x.Name=="Open" && x.MethodSig.Params.Count==2 && x.MethodSig.Params[0].FullName=="System.String" && x.MethodSig.Params[1].FullName=="System.Boolean");
 Console.WriteLine("Audio entry "+open.FullName);
 Check(test||open.MDToken.Raw==0x0600063b,"Unexpected clip token");
 bool wrapped=open.ReturnType.FullName==clip.FullName+"/Opened";
 Check(open.HasBody && open.IsStatic && (wrapped||open.ReturnType.FullName==clip.FullName),"Unsupported clip factory");
 Check(open.Body.Instructions.Any(i=>i.Operand is IMethod method && method.DeclaringType.FullName=="UnityStubs.Internal.AudioBackendAccess" && method.Name=="get_Backend"),"Expected backend access missing or already patched");
 var constructors=clip.Methods.Where(x=>x.IsInstanceConstructor&&x.HasBody).OrderBy(x=>x.MethodSig.Params.Count).ToArray();
 foreach(var c in constructors)Console.WriteLine("Found "+c.FullName);
 var callers=m.GetTypes().SelectMany(t=>t.Methods).Where(x=>x.HasBody&&x.Body.Instructions.Any(i=>i.Operand is IMethod called&&called.FullName==open.FullName)).ToArray();
 foreach(var c in callers)Console.WriteLine("Open caller "+c.FullName);
 var baseCtor=constructors.SelectMany(x=>x.Body.Instructions).Where(i=>i.OpCode==OpCodes.Call).Select(i=>i.Operand as IMethod).FirstOrDefault(x=>x!=null&&x.Name==".ctor"&&x.DeclaringType.FullName==clip.BaseType.FullName&&x.MethodSig.Params.Count==0);
 Check(baseCtor!=null,"No direct zero-argument base constructor");
 var ctor=constructors.First(x=>x.MethodSig.Params.All(p=>p.ElementType!=ElementType.ByRef&&p.ElementType!=ElementType.Ptr));
 var body=new CilBody{InitLocals=true};
 foreach(var p in ctor.MethodSig.Params){
    var local=new Local(p);body.Variables.Add(local);body.Instructions.Add(Instruction.Create(OpCodes.Ldloc,local));
 }
 body.Instructions.Add(Instruction.Create(OpCodes.Newobj,ctor));
 var setName=clip.BaseType.ResolveTypeDef()?.Methods.FirstOrDefault(x=>x.Name=="set_name"&&!x.IsStatic&&x.MethodSig.Params.Count==1&&x.MethodSig.Params[0].FullName=="System.String"&&x.IsPublic);
 if(setName!=null){
    body.Instructions.Add(Instruction.Create(OpCodes.Dup));
    body.Instructions.Add(Instruction.Create(OpCodes.Ldarg_0));
    body.Instructions.Add(Instruction.Create(OpCodes.Call,setName));
 }
 body.Instructions.Add(Instruction.Create(OpCodes.Ret));
 if(!wrapped)open.Body=body;
 void Replace(MethodDef method,params Instruction[] code){
   var b=new CilBody();foreach(var instruction in code)b.Instructions.Add(instruction);
   b.Instructions.Add(Instruction.Create(OpCodes.Ret));method.Body=b;
 }
 void SilentCtor(MethodDef c){
    var code=new List<Instruction>{Instruction.Create(OpCodes.Ldarg_0),Instruction.Create(OpCodes.Call,baseCtor)};
    var path=c.Parameters.FirstOrDefault(p=>p.Type.FullName=="System.String");
    if(path!=null&&setName!=null){
        code.Add(Instruction.Create(OpCodes.Ldarg_0));
        code.Add(Instruction.Create(OpCodes.Ldarg,path));
        code.Add(Instruction.Create(OpCodes.Call,setName));
    }
    Replace(c,code.ToArray());
 }
 var originals=m.GetTypes().SelectMany(t=>t.Methods).ToArray();
 var changed=new HashSet<MethodDef>();
 if(!wrapped){SilentCtor(ctor);changed.Add(open);}
 else{
    Check(callers.Length>0,"No internal Open callers");
    bool needsDefault=false;
    foreach(var c in callers){
       if(c.DeclaringType==clip && c.IsInstanceConstructor){
          SilentCtor(c);changed.Add(c);continue;
       }
       if(c.DeclaringType==clip && c.IsStatic && c.ReturnType.FullName==clip.FullName &&
          c.MethodSig.Params.Count>0 && c.MethodSig.Params[0].FullName=="System.String"){
          SilentCtor(ctor);c.Body=body;changed.Add(c);continue;
       }
       if(c.DeclaringType==clip && c.IsStatic && c.Name=="OpenForPrefetch" &&
          c.MethodSig.Params.Count==1 && c.MethodSig.Params[0].FullName=="System.String" &&
          c.ReturnType.FullName=="Waylith.Rendering.IPrefetchedAsset"){
         var load=callers.Single(x=>x.IsStatic&&x.DeclaringType==clip&&x.Name=="Load"&&x.ReturnType.FullName==clip.FullName&&
            x.MethodSig.Params.Select(p=>p.FullName).SequenceEqual(new[]{"System.String","System.Boolean"}));
         var iface=c.ReturnType.ToTypeDefOrRef();
         string lib=iface.DefinitionAssembly.Name.String;
         Check(Path.GetFileName(lib)==lib,"Invalid interface library");
         using var ext=lib==m.Assembly.Name.String?null:ModuleDefMD.Load(Path.Combine(args[2],lib+".dll"));
         var contract=(ext??m).GetTypes().Single(t=>t.FullName==iface.FullName);
         foreach(var fn in contract.Methods)Console.WriteLine("Prefetch contract "+fn.FullName);
         Check(contract.IsInterface&&contract.Interfaces.All(i=>i.Interface.FullName=="System.IDisposable"),"Unknown prefetch inheritance");
         var proxy=new TypeDefUser("WaylithCompatibility","SilentPrefetch80",m.CorLibTypes.Object.TypeDefOrRef){
            Attributes=TypeAttributes.Sealed|TypeAttributes.BeforeFieldInit};
         m.Types.Add(proxy);
         proxy.Interfaces.Add(new InterfaceImplUser(iface));
         var pathField=new FieldDefUser("path",new FieldSig(m.CorLibTypes.String),FieldAttributes.Private);
         proxy.Fields.Add(pathField);
         var init=new MethodDefUser(".ctor",MethodSig.CreateInstance(m.CorLibTypes.Void,m.CorLibTypes.String),
           MethodAttributes.Public|MethodAttributes.SpecialName|MethodAttributes.RTSpecialName|MethodAttributes.HideBySig);
         proxy.Methods.Add(init);
         var objInit=new MemberRefUser(m,".ctor",MethodSig.CreateInstance(m.CorLibTypes.Void),proxy.BaseType);
         Replace(init,Instruction.Create(OpCodes.Ldarg_0),Instruction.Create(OpCodes.Call,objInit),
           Instruction.Create(OpCodes.Ldarg_0),Instruction.Create(OpCodes.Ldarg_1),Instruction.Create(OpCodes.Stfld,pathField));
         var importer=new Importer(m,ImporterOptions.TryToUseTypeDefs);
         void Implement(string name,MethodSig sig){
            var fn=new MethodDefUser(name,sig,MethodAttributes.Public|MethodAttributes.Virtual|MethodAttributes.Final|MethodAttributes.NewSlot|MethodAttributes.HideBySig);
            proxy.Methods.Add(fn);
            var ret=sig.RetType.FullName;
            if(ret=="System.Int64"&&name=="get_Bytes"&&sig.Params.Count==0)Replace(fn,Instruction.Create(OpCodes.Ldc_I8,0L));
            else if(ret=="System.Void"&&(name=="Dispose"||name=="Release")&&sig.Params.Count==0)Replace(fn);
            else if(ret=="System.Object"||ret==clip.FullName||ret==clip.BaseType.FullName)
              Replace(fn,Instruction.Create(OpCodes.Ldarg_0),Instruction.Create(OpCodes.Ldfld,pathField),Instruction.CreateLdcI4(0),Instruction.Create(OpCodes.Call,load));
            else if(ret=="System.String"&&(name=="get_Path"||name=="get_Name"))
              Replace(fn,Instruction.Create(OpCodes.Ldarg_0),Instruction.Create(OpCodes.Ldfld,pathField));
            else throw new InvalidDataException("Unsupported prefetch member "+fn.FullName);
         }
         foreach(var fn in contract.Methods.Where(f=>f.IsAbstract)){
            Check(!fn.IsStatic&&!fn.HasGenericParameters&&!fn.MethodSig.Params.Any(p=>p.IsByRef),"Unsupported contract "+fn.FullName);
            Implement(fn.Name.String,importer.Import(fn.MethodSig));
         }
         if(contract.Interfaces.Count>0&&!proxy.Methods.Any(f=>f.Name=="Dispose"&&f.MethodSig.Params.Count==0))
           Implement("Dispose",MethodSig.CreateInstance(m.CorLibTypes.Void));
         Replace(c,Instruction.Create(OpCodes.Ldarg_0),Instruction.Create(OpCodes.Newobj,init));
         changed.Add(c);continue;
       }
       var il=c.Body.Instructions;
       for(int k=0;k<il.Count;k++){
          if(!(il[k].Operand is IMethod target)||target.FullName!=open.FullName)continue;
          int j=k+1;while(j<il.Count&&il[j].OpCode==OpCodes.Nop)j++;
          Check(il[k].OpCode==OpCodes.Call&&j<il.Count&&il[j].OpCode==OpCodes.Newobj&&il[j].Operand is IMethod,"Unexpected Open consumer in "+c.FullName);
          var receiver=(IMethod)il[j].Operand;
          var destCtor=constructors.Single(x=>x.FullName==receiver.FullName&&x.MethodSig.Params.Last().FullName==open.ReturnType.FullName);
          SilentCtor(destCtor);changed.Add(destCtor);needsDefault=true;
       }
    }
    if(needsDefault){
       var b=new CilBody{InitLocals=true};var result=new Local(open.ReturnType);
       b.Variables.Add(result);b.Instructions.Add(Instruction.Create(OpCodes.Ldloc,result));
       b.Instructions.Add(Instruction.Create(OpCodes.Ret));open.Body=b;changed.Add(open);
    }
    Check(changed.Count>0,"No supported clip consumer");
    Console.WriteLine("Opened wrapper verified, silent paths "+changed.Count);
 }
 int muted=0;
 foreach(var type in m.GetTypes().Where(t=>t==clip || t.FullName=="UnityEngine.AudioSource")){
   foreach(var x in type.Methods.Where(x=>x.HasBody&&!x.IsConstructor&&x!=open)){
     string n=x.Name.String;
     if(x.ReturnType.ElementType==ElementType.Void && (n=="Play"||n=="PlayOneShot"||n=="PlayDelayed"||n=="PlayScheduled"||n=="PlayClipAtPoint"||n=="Stop"||n=="Pause"||n=="UnPause"||n=="SetScheduledStartTime"||n=="SetScheduledEndTime")){
        Replace(x);muted++;continue;
     }
     if(n=="get_isPlaying"&&x.ReturnType.ElementType==ElementType.Boolean)Replace(x,Instruction.CreateLdcI4(0));
     if(type!=clip)continue;
     if(n=="get_length"&&x.ReturnType.ElementType==ElementType.R4)Replace(x,Instruction.Create(OpCodes.Ldc_R4,1f));
     if(x.ReturnType.ElementType==ElementType.I4&&(n=="get_samples"||n=="get_frequency"||n=="get_channels"))Replace(x,Instruction.CreateLdcI4(n=="get_channels"?1:48000));
     if((n=="LoadAudioData"||n=="UnloadAudioData")&&x.ReturnType.ElementType==ElementType.Boolean)Replace(x,Instruction.CreateLdcI4(1));
     if(n=="get_loadState"&&x.ReturnType.FullName=="UnityEngine.AudioDataLoadState")Replace(x,Instruction.CreateLdcI4(2));
   }
 }
 Console.WriteLine("Silent playback methods "+muted);
 if(!test&&args.Length==3){
   var data=Path.Combine(args[2],"Data","Core");
   if(Directory.Exists(data)){
     int total=0,hits=0;
     foreach(var path in Directory.EnumerateFiles(data,"*.xml",SearchOption.AllDirectories)){
        total++;
        if(File.ReadLines(path).Any(l=>l.Contains("<ExpansionDef")||l.Contains("<RimWorld.ExpansionDef"))){
            Console.WriteLine("Check on SD: "+Path.GetRelativePath(args[2],path));hits++;
        }
     }
     Console.WriteLine($"Scanned {total} Core XML files, {hits} with expansion tags");
   }else Console.WriteLine("Core XML directory unavailable for optional scan");
 }
 var opts=new ModuleWriterOptions(m);opts.MetadataOptions.Flags|=MetadataFlags.PreserveAll;
 using var buffer=new MemoryStream();m.Write(buffer,opts);
 var patched=buffer.ToArray();
 using var check=ModuleDefMD.Load(patched);
 foreach(var patchedMethod in changed){
   var saved=(MethodDef)check.ResolveToken(patchedMethod.MDToken.Raw);
   Check(saved.HasBody&&saved.Body.Instructions.Last().OpCode==OpCodes.Ret&&
      !saved.Body.Instructions.Any(i=>i.Operand is IMethod callee&&(callee.FullName==open.FullName||callee.Name=="get_Backend")),"Silent path verification failed");
 }
 foreach(var method in originals)
    Check((check.ResolveToken(method.MDToken.Raw) as MethodDef)?.FullName==method.FullName,"Method token changed "+method.FullName);
 if(!test){
    var count=check.GetTypes().Sum(x=>x.Methods.Count);
    lines[row]=$"{Hash(patched)} {patched.Length} {count} {file}";
 }
 Check(!Directory.Exists(dest)&&!File.Exists(dest),"Choose a new output folder");
 string temp=dest+".tmp-"+Guid.NewGuid().ToString("N");
 Directory.CreateDirectory(temp);
 try{
    File.WriteAllBytes(Path.Combine(temp,file),patched);
    if(!test)File.WriteAllLines(Path.Combine(temp,"assemblies.sha256"),lines);
    Directory.Move(temp,dest);
 }finally{if(Directory.Exists(temp))Directory.Delete(temp,true);}
 Console.WriteLine("Alpha080d verified silent clip factory and method tokens in "+dest);
 return 0;
}catch(Exception e){Console.Error.WriteLine("Alpha080d stopped: "+e.Message);return 1;}