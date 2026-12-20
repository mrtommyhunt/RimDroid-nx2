// SPDX-License-Identifier: GPL-3.0-or-later
using Mono.Cecil;
using Mono.Cecil.Cil;
using System.Security.Cryptography;

static class Update {
 static void Require(bool ok,string msg){if(!ok)throw new InvalidDataException(msg);}
 static string Hash(string path)=>Convert.ToHexString(SHA256.HashData(File.ReadAllBytes(path))).ToLowerInvariant();
 static void Boot(ModuleDefinition m){
    var boot=m.GetType("RimWorldWaylith.Bootstrap")?.Methods.SingleOrDefault(x=>x.Name=="Initialize" && x.Parameters.Count==1 && x.ReturnType.FullName=="System.Void");
    Require(boot?.HasBody==true,"Bootstrap.Initialize signature mismatch");
    var code=boot.Body.Instructions;
    Instruction Site(string name,OpCode op){
        var hits=code.Where(i=>i.OpCode==op && i.Operand is MethodReference r && r.Name==name && (name!="Install" || r.DeclaringType.FullName=="RimWorldWaylith.PrepatcherCompat")).ToArray();
        Require(hits.Length==1,"Expected one "+name+" in Bootstrap.Initialize, found "+hits.Length);
        var r=(MethodReference)hits[0].Operand;
        Require(!r.HasThis && r.ReturnType.FullName=="System.Void","Unexpected callback "+r.FullName);
        return hits[0];
    }
    var eager=Site("Install",OpCodes.Call);
    var load=Site("ProcessModAssemblies",OpCodes.Ldftn);
    var tick=Site("ApplyPendingAtFrameBoundary",OpCodes.Ldftn);
    var setup=(MethodReference)eager.Operand;
    var process=(MethodReference)load.Operand;
    var poll=(MethodReference)tick.Operand;
    Require(setup.DeclaringType.FullName=="RimWorldWaylith.PrepatcherCompat" && !setup.HasParameters &&
            process.DeclaringType.FullName==setup.DeclaringType.FullName && !poll.HasParameters &&
            process.Parameters.Count==1 && process.Parameters[0].ParameterType.FullName=="System.Collections.Generic.IReadOnlyList`1<System.Reflection.Assembly>","Unsupported mod callback shape");
    var shim=new TypeDefinition("WaylithPort","DeferredMods55",TypeAttributes.Abstract|TypeAttributes.Sealed|TypeAttributes.NotPublic,m.TypeSystem.Object);
    m.Types.Add(shim);
    var enabled=new FieldDefinition("Loaded",FieldAttributes.Static|FieldAttributes.Private,m.TypeSystem.Boolean);
    shim.Fields.Add(enabled);
    var list=(GenericInstanceType)process.Parameters[0].ParameterType;
    var source=new TypeReference("System.Collections.Generic","IReadOnlyCollection`1",m,list.ElementType.Scope);
    source.GenericParameters.Add(new GenericParameter("T",source));
    var collection=new GenericInstanceType(source);
    collection.GenericArguments.Add(list.GenericArguments[0]);
    var length=new MethodReference("get_Count",m.TypeSystem.Int32,collection){HasThis=true};
    foreach(var point in new[]{tick,load}){
        bool loading=point==load;
        var bridge=new MethodDefinition(loading?"BindIfPresent":"PollIfLoaded",MethodAttributes.Static|MethodAttributes.Assembly,m.TypeSystem.Void);
        shim.Methods.Add(bridge);
        var il=bridge.Body.GetILProcessor();
        var finish=Instruction.Create(OpCodes.Ret);
        if(loading){
            bridge.Parameters.Add(new ParameterDefinition(list));
            il.Emit(OpCodes.Ldarg_0);il.Emit(OpCodes.Brfalse,finish);
            il.Emit(OpCodes.Ldarg_0);il.Emit(OpCodes.Callvirt,length);
            il.Emit(OpCodes.Brfalse,finish);
            il.Emit(OpCodes.Ldarg_0);il.Emit(OpCodes.Call,process);
            il.Emit(OpCodes.Ldc_I4_1);il.Emit(OpCodes.Stsfld,enabled);
        }else{
            il.Emit(OpCodes.Ldsfld,enabled);il.Emit(OpCodes.Brfalse,finish);il.Emit(OpCodes.Call,poll);
        }
        il.Append(finish);
        point.Operand=bridge;
    }
    eager.OpCode=OpCodes.Nop;eager.Operand=null;
    Console.WriteLine("Alpha055 deferred mod startup, original nonempty callback retained");
 }
 static void Clock(ModuleDefinition m){
    var t=m.GetType("Waylith.Profiling.ProfilerClock");
    var stamp=t?.Methods.SingleOrDefault(x=>x.Name=="GetTimestamp" && x.IsStatic && !x.HasParameters && x.ReturnType.FullName=="System.Int64");
    var init=t?.Methods.SingleOrDefault(x=>x.Name==".cctor");
    Require(stamp?.HasBody==true && init?.HasBody==true,"ProfilerClock ABI mismatch");
    var fallback=stamp.Body.Instructions.Select(i=>i.Operand).OfType<MethodReference>().FirstOrDefault(x=>x.FullName=="System.Int64 System.Diagnostics.Stopwatch::GetTimestamp()");
    var c=init.Body.Instructions;
    var set=c.SingleOrDefault(i=>i.OpCode==OpCodes.Stsfld && i.Operand is FieldReference f && f.Name=="UsesTimeStampCounter" && f.FieldType.FullName=="System.Boolean");
    var choose=set?.Previous;
    Require(fallback!=null && choose?.OpCode==OpCodes.Call && choose.Operand is MethodReference pick && pick.Name=="HasInvariantTimeStampCounter" && !pick.HasThis && !pick.HasParameters && pick.ReturnType.FullName=="System.Boolean","Unrecognized clock selector or fallback");
    choose.OpCode=OpCodes.Ldc_I4_0;choose.Operand=null;
    stamp.Body=new MethodBody(stamp);
    var il=stamp.Body.GetILProcessor();
    il.Emit(OpCodes.Call,fallback);il.Emit(OpCodes.Ret);
    Console.WriteLine("Alpha055 Stopwatch selected for profiler timing");
 }
 static int Main(string[] args){
  try{
    if(args.Length==2 && args[0]=="--test-row"){
        using var a=ModuleDefinition.ReadModule(args[1]);
        Console.WriteLine($"{Hash(args[1])} {new FileInfo(args[1]).Length} {a.GetTypes().Sum(t=>t.Methods.Count)} {Path.GetFileName(args[1])}");
        return 0;
    }
    Require(args.Length==2,"Usage: dotnet Update.dll <staged game directory> <new output directory>");
    string root=Path.GetFullPath(args[0]),dest=Path.GetFullPath(args[1]);
    Require(!Directory.Exists(dest) && !File.Exists(dest),"Choose a new output directory");
    string In(string f)=>Path.Combine(root,f);
    var lines=File.ReadAllLines(In("assemblies.sha256"));
    Require(lines.Length>0 && lines.Length<=512,"Invalid manifest size");
    using var resolver=new DefaultAssemblyResolver();
    resolver.AddSearchDirectory(root);
    resolver.AddSearchDirectory(Path.GetDirectoryName(typeof(object).Assembly.Location)!);
    ModuleDefinition Read(string path)=>ModuleDefinition.ReadModule(path,new ReaderParameters{AssemblyResolver=resolver,InMemory=true});
    var tmp=dest+".partial-"+Guid.NewGuid().ToString("N");
    Directory.CreateDirectory(tmp);
    foreach(var file in new[]{"Waylith.ReadOnlyMaps.dll","RimWorld.dll","Waylith.dll"}){
        var id=Array.FindIndex(lines,l=>l.EndsWith(" "+file,StringComparison.Ordinal));
        Require(id>=0 && lines.Count(l=>l.EndsWith(" "+file,StringComparison.Ordinal))==1,"Manifest entry missing or repeated for "+file);
        using var m=Read(In(file));
        var count=m.GetTypes().Sum(t=>t.Methods.Count);
        Require(lines[id]==$"{Hash(In(file))} {new FileInfo(In(file)).Length} {count} {file}","Manifest mismatch for "+file);
        if(file=="Waylith.ReadOnlyMaps.dll")continue;
        var tokens=m.GetTypes().SelectMany(t=>t.Methods).Select(x=>(x.MetadataToken,x.FullName)).ToArray();
        if(file=="RimWorld.dll"){
            Require(m.Assembly.Name.Version==new Version(1,7,5028,893) && m.EntryPoint?.FullName=="System.Int32 RimWorldWaylith.Program::Main(System.String[])","Expected RimWorld 1.7.5028 rev893");
            Boot(m);
        }else{
            Require(m.AssemblyReferences.Any(x=>x.Name=="Waylith.ReadOnlyMaps"),"Expected Alpha053b asset reader");
            Clock(m);
        }
        var output=Path.Combine(tmp,file);
        m.Write(output);
        using var verified=Read(output);
        foreach(var (token,name) in tokens)Require((verified.LookupToken(token) as MethodDefinition)?.FullName==name,"Method token changed "+name);
        int rows=verified.GetTypes().Sum(t=>t.Methods.Count);
        lines[id]=$"{Hash(output)} {new FileInfo(output).Length} {rows} {file}";
    }
    File.WriteAllLines(Path.Combine(tmp,"assemblies.sha256"),lines);
    Directory.Move(tmp,dest);
    Console.WriteLine("Alpha055 verified and staged at "+dest);
    return 0;
  }catch(Exception ex){Console.Error.WriteLine("Alpha055 stopped: "+ex.Message);return 1;}
 }
}