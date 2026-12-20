// SPDX-License-Identifier: GPL-3.0-or-later
using Mono.Cecil;
using Mono.Cecil.Cil;
using System.Security.Cryptography;
using System.Text.RegularExpressions;

static partial class Prepare {
    static void Check(bool ok,string why){if(!ok)throw new InvalidDataException(why);}
    static string Hash(string p){using var stream=File.OpenRead(p);return Convert.ToHexString(SHA256.HashData(stream)).ToLowerInvariant();}
    static void Regular(string p){Check((File.GetAttributes(p)&FileAttributes.ReparsePoint)==0,"Link refused "+p);}
    static void Tree(string src,string dst){
        Regular(src);Directory.CreateDirectory(dst);
        foreach(var item in Directory.EnumerateFileSystemEntries(src)){
            Regular(item);
            string target=Path.Combine(dst,Path.GetFileName(item));
            if(Directory.Exists(item))Tree(item,target);
            else if(!Regex.IsMatch(item,@"\.(dll|so|dylib|exe)(\.|$)",RegexOptions.IgnoreCase))File.Copy(item,target);
        }
    }
    static MethodDefinition Native(ModuleDefinition m,TypeDefinition t,string name,TypeReference result,params TypeReference[] args){
        var scope=new ModuleReference("WaylithNX2");
        m.ModuleReferences.Add(scope);
        var call=new MethodDefinition(name,MethodAttributes.Static|MethodAttributes.Private|MethodAttributes.PInvokeImpl,result);
        call.PInvokeInfo=new PInvokeInfo(PInvokeAttributes.CallConvCdecl|PInvokeAttributes.NoMangle,name,scope);
        call.ImplAttributes=MethodImplAttributes.PreserveSig;
        foreach(var a in args)call.Parameters.Add(new ParameterDefinition(a));
        t.Methods.Add(call);return call;
    }
    // Work only on freshly copied, unsigned IL. Match semantic call sites rather than offsets.
    static void Window(ModuleDefinition m){
        var t=m.Types.Single(v=>v.Name=="OffscreenPlatform");
        var literals=t.Methods.Where(v=>v.HasBody).SelectMany(v=>v.Body.Instructions)
            .Where(i=>i.OpCode==OpCodes.Ldstr && (string)i.Operand=="VK_EXT_headless_surface").ToArray();
        Check(literals.Length==1,"offscreen extension");
        var surface=m.Types.Single(v=>v.Name=="VulkanSurface");
        var f=surface.Methods.Single(x=>x.Name=="Create" && x.IsStatic && x.Parameters.Count==3 &&
            x.ReturnType.MetadataType==MetadataType.UInt64 && x.Parameters[0].ParameterType.Name=="SurfaceHandle" &&
            x.Parameters[1].ParameterType.MetadataType==MetadataType.IntPtr && x.Parameters[2].ParameterType.MetadataType==MetadataType.IntPtr);
        var import=Native(m,surface,"Rd22Surface",m.TypeSystem.UInt64,m.TypeSystem.IntPtr,m.TypeSystem.IntPtr);
        literals[0].Operand="VK_NN_vi_surface";
        f.Body=new MethodBody(f);
        var il=f.Body.GetILProcessor();
        il.Emit(OpCodes.Ldarg_1);il.Emit(OpCodes.Ldarg_2);il.Emit(OpCodes.Call,import);il.Emit(OpCodes.Ret);
    }
    static void Engine(ModuleDefinition m,int off,int auto){
        var f=m.Types.Single(t=>t.FullName=="Waylith.EngineApplication").Methods.Single(x=>x.Name=="CreatePlatformOptions");
        var call=f.Body.Instructions.Single(i=>i.Operand is MethodReference r && r.Name=="set_Backend" &&
            r.Parameters.Count==1 && r.Parameters[0].ParameterType.FullName=="Waylith.Windowing.Backend");
        var sites=f.Body.Instructions.Where(i=>i.Offset<call.Offset && i.Operand is MethodReference r && r.Name=="get_Headless").ToArray();
        Check(sites.Length==1 && auto==0,"backend selection");
        var branch=sites[0].Next;
        Check(branch.OpCode.Code is Code.Brtrue or Code.Brtrue_S,"headless condition");
        var normal=branch.Next;
        Check(normal.OpCode.Code==Code.Ldc_I4_0 && normal.Next.OpCode.FlowControl==FlowControl.Branch &&
            ReferenceEquals(normal.Next.Operand,call),"backend default branch");
        Check(off<=8,"unsupported backend constant");
        normal.OpCode=new[]{OpCodes.Ldc_I4_0,OpCodes.Ldc_I4_1,OpCodes.Ldc_I4_2,OpCodes.Ldc_I4_3,OpCodes.Ldc_I4_4,OpCodes.Ldc_I4_5,OpCodes.Ldc_I4_6,OpCodes.Ldc_I4_7,OpCodes.Ldc_I4_8}[off];
    }
    static bool LookupType(TypeReference type){
        if(type.MetadataType==MetadataType.IntPtr)return true;
        return type is FunctionPointerType fn && !fn.HasThis && !fn.ExplicitThis &&
            fn.ReturnType.FullName=="Brutal.VulkanApi.PfnVkVoidFunction" &&
            fn.Parameters.Count==2 &&
            fn.Parameters[0].ParameterType.FullName=="Brutal.VulkanApi.VkInstance" &&
            fn.Parameters[1].ParameterType is PointerType ptr &&
            ptr.ElementType.MetadataType==MetadataType.Byte;
    }
    static void VerifyVulkan(ModuleDefinition m){
        var t=m.Types.Single(t=>t.FullName=="Brutal.VulkanApi.Vulkan");
        var ctor=t.Methods.Single(x=>x.IsConstructor && x.IsStatic);
        Check(!m.GetTypes().SelectMany(x=>x.Methods).Where(x=>x.HasBody).SelectMany(x=>x.Body.Instructions)
            .Any(i=>i.Operand is FieldReference field && field.DeclaringType.FullName==t.FullName && field.Name=="Dll"),
            "Residual Vulkan handle use");
        var bridge=t.Methods.Single(x=>x.Name=="Rd22Lookup");
        Check(bridge.IsPInvokeImpl && bridge.PInvokeInfo.Module.Name=="WaylithNX2" &&
            bridge.PInvokeInfo.EntryPoint=="Rd22Lookup" && bridge.Parameters.Count==0 &&
            bridge.ReturnType.MetadataType==MetadataType.IntPtr,"Vulkan bridge");
        var code=ctor.Body.Instructions;
        var call=code.Single(i=>i.OpCode.Code==Code.Call && i.Operand is MethodReference r &&
            r.FullName==bridge.FullName);
        var next=code.First(i=>i.Offset>call.Offset && i.OpCode.Code!=Code.Nop);
        Check(next.OpCode.Code==Code.Newobj && next.Operand is MethodReference c &&
            c.DeclaringType.Name=="VkGetInstanceProcAddr" && c.Parameters.Count==1 &&
            LookupType(c.Parameters[0].ParameterType) && next.Next?.OpCode.Code==Code.Stsfld,
            "Vulkan constructor readback");
    }
    static bool LoaderWrites(Instruction[] ops,string owner){
        var stores=ops.Where(i=>i.OpCode.Code==Code.Stsfld).ToArray();
        if(ops.Any(i=>i.OpCode.Code is Code.Stfld or Code.Starg or Code.Starg_S or Code.Stobj or Code.Cpobj))return false;
        return stores.Length==0 || (stores.Length==3 &&
            stores.Select(i=>i.Offset).SequenceEqual(new[]{0x39,0x64,0x8f}) &&
            stores.All(i=>i.Previous?.OpCode.Code==Code.Call && i.Operand is FieldReference f &&
                f.DeclaringType.FullName==owner && f.Name=="Dll" && f.FieldType.MetadataType==MetadataType.IntPtr));
    }
    static bool ResolverReturn(MethodDefinition method,Instruction op,TypeDefinition t)=>
        method.DeclaringType.DeclaringType==t && method.DeclaringType.Name=="<>c" &&
        method.Name=="<.cctor>b__14_0" && method.ReturnType.MetadataType==MetadataType.IntPtr &&
        method.Parameters.Select(p=>p.ParameterType.FullName).SequenceEqual(new[]{
            "System.String","System.Reflection.Assembly","System.Nullable`1<System.Runtime.InteropServices.DllImportSearchPath>"}) &&
        op.Offset==0x13 && op.OpCode.Code==Code.Ldsfld && op.Next?.OpCode.Code==Code.Ret &&
        op.Operand is FieldReference f && f.FieldType.MetadataType==MetadataType.IntPtr;
    static void Vulkan(ModuleDefinition m){
        var t=m.Types.Single(t=>t.FullName=="Brutal.VulkanApi.Vulkan");
        var init=t.Methods.Single(x=>x.IsConstructor&&x.IsStatic);
        var get=init.Body.Instructions.Single(i=>i.Operand is MethodReference r && r.DeclaringType.FullName=="System.Runtime.InteropServices.NativeLibrary" &&
            r.Name=="GetExport" && i.Previous.Operand as string=="vkGetInstanceProcAddr");
        var dest=get.Next;
        Check(dest.OpCode.Code==Code.Newobj && dest.Operand is MethodReference ctor && ctor.Parameters.Count==1 &&
            ctor.Name==".ctor" && ctor.DeclaringType.Name=="VkGetInstanceProcAddr" &&
            get.Operand is MethodReference export && export.ReturnType.MetadataType==MetadataType.IntPtr &&
            LookupType(ctor.Parameters[0].ParameterType) && dest.Next?.OpCode.Code==Code.Stsfld &&
            init.Body.ExceptionHandlers.Count==0,"Vulkan lookup ABI");
        // Preserve the constructor and all subsequent initialization. Refuse other side effects.
        var code=init.Body.Instructions;
        var start=code.First(i=>i.Operand is MethodReference r && r.Name=="IsWindows");
        var loader=code.Where(i=>i.Offset>=start.Offset&&i.Offset<get.Offset).ToArray();
        Check(start.Offset<get.Offset && LoaderWrites(loader,t.FullName),"loader side effects");
        bool Enters(Instruction target)=>target.Offset>start.Offset && target.Offset<=get.Offset;
        Check(!code.Any(i=>(i.Offset<start.Offset||i.Offset>get.Offset) &&
            ((i.Operand is Instruction jump && Enters(jump)) ||
             (i.Operand is Instruction[] jumps && jumps.Any(Enters)))),"loader branches");
        // This bridge supplies a resident function pointer, never a desktop library handle.
        var uses=(from method in m.GetTypes().SelectMany(x=>x.Methods) where method.HasBody
                  from op in method.Body.Instructions
                  where op.Operand is FieldReference f && f.DeclaringType.FullName==t.FullName &&
                    f.Name=="Dll" && !loader.Contains(op)
                  select (method,op)).ToList();
        if(uses.Count!=0){
            Check(uses.Count==1,"Unexpected Vulkan handle references");
            var (method,op)=uses.Single();
            Check(ResolverReturn(method,op,t),"Unexpected Dll resolver ABI");
            // A zero resolver result delegates to normal binding and the native host import hook.
            var zero=loader.Single(i=>i.OpCode.Code==Code.Ldsfld && i.Operand is FieldReference z &&
                z.DeclaringType.FullName=="System.IntPtr" && z.Name=="Zero" && z.FieldType.MetadataType==MetadataType.IntPtr);
            op.Operand=zero.Operand;
        }
        var import=Native(m,t,"Rd22Lookup",m.TypeSystem.IntPtr);
        foreach(var i in code.Where(i=>i.Offset>start.Offset&&i.Offset<=get.Offset)){i.OpCode=OpCodes.Nop;i.Operand=null;}
        start.OpCode=OpCodes.Call;start.Operand=import;
    }
    static DefaultAssemblyResolver StagedResolver(string root){
        var resolver=new DefaultAssemblyResolver();
        foreach(var dir in resolver.GetSearchDirectories())resolver.RemoveSearchDirectory(dir);
        resolver.AddSearchDirectory(Path.GetFullPath(root));
        return resolver;
    }
    static ModuleDefinition OpenImage(string path,IAssemblyResolver resolver)=>
        ModuleDefinition.ReadModule(path,new ReaderParameters{InMemory=true,AssemblyResolver=resolver});
    static void VerifyDependency(ModuleDefinition image, ModuleDefinition target){
        foreach(var reference in image.AssemblyReferences.Where(r=>r.Name==target.Assembly.Name.Name)){
            var resolved=image.AssemblyResolver.Resolve(reference);
            Check(resolved.Name.FullName==reference.FullName && resolved.MainModule.Mvid==target.Mvid,
                "Staged identity mismatch "+reference.FullName);
            Console.WriteLine($"Resolved {reference.FullName} for {image.Name}");
        }
    }
    static void Adapt(string root){
        using var resolver=StagedResolver(root);
        string[] names={"Waylith.Windowing.dll","Waylith.dll","Brutal.Vulkan.dll"};
        var paths=names.Select(n=>Path.Combine(root,n)).ToArray();
        using var w=OpenImage(paths[0],resolver);
        using var e=OpenImage(paths[1],resolver);
        using var v=OpenImage(paths[2],resolver);
        var modules=new[]{w,e,v};
        VerifyDependency(w,v);VerifyDependency(e,v);
        Check(modules.All(m=>!m.Assembly.Name.HasPublicKey && m.Attributes.HasFlag(ModuleAttributes.ILOnly)),"unsigned IL required");
        var backend=w.Types.Single(t=>t.FullName=="Waylith.Windowing.Backend");
        int off=Convert.ToInt32(backend.Fields.Single(f=>f.Name=="Offscreen").Constant);
        int auto=Convert.ToInt32(backend.Fields.Single(f=>f.HasConstant && Convert.ToInt32(f.Constant)==0).Constant);
        Check(off>0 && off<128,"offscreen enum");
        Window(w);Engine(e,off,auto);Vulkan(v);
        for(int i=0;i<3;i++){
            modules[i].Write(paths[i]+".stage");
            using var check=OpenImage(paths[i]+".stage",resolver);
            if(i==2)VerifyVulkan(check);
            Check(check.Assembly.Name.FullName==modules[i].Assembly.Name.FullName,"assembly identity");
        }
        for(int i=0;i<3;i++)File.Move(paths[i]+".stage",paths[i],true);
    }
    static string[] Framework(string dir){
        var files=new List<string>();
        foreach(var line in File.ReadLines(Path.Combine(dir,"SHA256SUMS"))){
            Check(Regex.IsMatch(line,@"^[0-9a-f]{64}  [A-Za-z0-9_.+-]+\.dll$"),"framework manifest");
            var name=line.Substring(66);
            var path=Path.Combine(dir,name);
            Regular(path);
            Check(name!="System.Private.CoreLib.dll" && Hash(path)==line.Substring(0,64),"framework hash "+name);
            using var image=ModuleDefinition.ReadModule(path);
            Check(image.Assembly.Name.Name+".dll"==name && image.Attributes.HasFlag(ModuleAttributes.ILOnly)
                && !image.Assembly.CustomAttributes.Any(a=>a.AttributeType.FullName=="System.Runtime.CompilerServices.ReferenceAssemblyAttribute"),"framework identity "+name);
            files.Add(path);
        }
        Check(files.Count>=100 && files.Any(x=>Path.GetFileName(x)=="System.Runtime.dll"),"incomplete framework");
        return files.ToArray();
    }
    static int Main(string[] args){
        if(args.Length==1 && args[0]=="--test"){
            using var mod=ModuleDefinition.CreateModule("Synthetic",ModuleKind.Dll);
            Check(!LoaderWrites(new[]{Instruction.Create(OpCodes.Stsfld,new FieldReference("Other",mod.TypeSystem.IntPtr,mod.TypeSystem.Object))},"System.Object"),"refuse unknown write");
            var fn=new FunctionPointerType();
            fn.ReturnType=new TypeReference("Brutal.VulkanApi","PfnVkVoidFunction",mod,mod);
            fn.Parameters.Add(new ParameterDefinition(new TypeReference("Brutal.VulkanApi","VkInstance",mod,mod)));
            fn.Parameters.Add(new ParameterDefinition(new PointerType(mod.TypeSystem.Byte)));
            Check(LookupType(fn) && LookupType(mod.TypeSystem.IntPtr),"Vulkan ABI positive");
            fn.Parameters[1].ParameterType=new PointerType(mod.TypeSystem.Int32);
            Check(!LookupType(fn) && !LookupType(mod.TypeSystem.UInt64),"Vulkan ABI negative");
            var t=new TypeDefinition("Test","Bridge",TypeAttributes.Public,mod.TypeSystem.Object);
            mod.Types.Add(t);Native(mod,t,"Rd22Lookup",mod.TypeSystem.IntPtr);
            using var mem=new MemoryStream();mod.Write(mem);mem.Position=0;
            using var check=ModuleDefinition.ReadModule(mem);
            Check(check.GetType("Test.Bridge").Methods.Single().PInvokeInfo.EntryPoint=="Rd22Lookup","bridge test");
            return 0;
        }
        if(args.Length!=2){Console.WriteLine("dotnet Prepare.dll <Linux RimWorld folder> <SD card root>");return 2;}
        try{
            if(args[0]=="--test-map"){Redirect53(args[1],"Sample.dll");return 0;}
            if(args[0]=="--fixture"){Check(ConvertImage(args[1]),"fixture");return 0;}
            if(args[0]=="--resolver-test"){
                using var resolver=StagedResolver(args[1]);
                using var consumer=OpenImage(Path.Combine(args[1],"Consumer.dll"),resolver);
                using var vk=OpenImage(Path.Combine(args[1],"Brutal.Vulkan.dll"),resolver);
                Check(consumer.AssemblyReferences.Any(x=>x.Name=="Brutal.Vulkan"),"fixture reference");
                VerifyDependency(consumer,vk);
                var stage=Path.Combine(args[1],"Consumer.stage");
                consumer.Write(stage);
                using var reread=OpenImage(stage,resolver);
                VerifyDependency(reread,vk);
                Check((int)reread.GetType("ConsumerType").CustomAttributes.Single().ConstructorArguments.Single().Value==7,"enum readback");
                return 0;
            }
            if(args[0]=="--audit"){
                Console.WriteLine($"Verified {Framework(args[1]).Length} target framework assemblies");
                return 0;
            }
            if(args[0]=="--inspect"){
                using var module=ModuleDefinition.ReadModule(Path.Combine(args[1],"Brutal.Vulkan.dll"));
                Handles(module); ConvertImage(Path.Combine(args[1],"RimWorld.dll"),true);
                var type=module.Types.Single(t=>t.FullName=="Brutal.VulkanApi.Vulkan");
                var init=type.Methods.Single(x=>x.IsConstructor && x.IsStatic);
                var calls=init.Body.Instructions.Where(i=>i.Operand is MethodReference r &&
                    r.Name=="GetExport" && i.Previous?.Operand as string=="vkGetInstanceProcAddr").ToList();
                Console.WriteLine($"Alpha030 Vulkan lookup count={calls.Count} handlers={init.Body.ExceptionHandlers.Count}");
                foreach(var call in calls){
                    var start=init.Body.Instructions.FirstOrDefault(i=>i.Operand is MethodReference m && m.Name=="IsWindows");
                    if(start!=null && start.Offset<call.Offset){
                        foreach(var op in init.Body.Instructions.Where(i=>i.Offset>=start.Offset && i.Offset<call.Offset &&
                                (i.OpCode.Code==Code.Stsfld || i.OpCode.Code==Code.Stfld || i.OpCode.Code==Code.Starg || i.OpCode.Code==Code.Starg_S))){
                            var field=op.Operand as FieldReference;
                            Console.WriteLine($"Loader write at {op.Offset:x4} {op.OpCode.Name} target={field?.Name ?? "argument"} type={field?.FieldType.FullName} previous={op.Previous?.OpCode.Name} following={op.Next?.OpCode.Name}");
                        }
                    }
                    var next=call.Next;
                    Console.WriteLine($"Result={((MethodReference)call.Operand).ReturnType.FullName} next={next?.OpCode.Name} following={next?.Next?.OpCode.Name}");
                    if(next?.Operand is MethodReference c)
                        Console.WriteLine($"Constructor={c.DeclaringType.Name} parameter types={string.Join(",",c.Parameters.Select(v=>v.ParameterType.FullName))}");
                }
                return calls.Count==1?0:1;
            }
            var src=Path.GetFullPath(args[0]);Regular(src);
            var output=Path.GetFullPath(Path.Combine(args[1],"switch","waylith-alpha030-game"));
            Check(!output.StartsWith(src.TrimEnd(Path.DirectorySeparatorChar)+Path.DirectorySeparatorChar,StringComparison.OrdinalIgnoreCase),"stage outside source");
            Check(!Directory.Exists(output),"Destination exists. Move it aside first.");
            string FileAt(string name)=>Path.Combine(src,name);
            var version=File.ReadAllText(FileAt("Version.txt")).Trim();
            Check(version=="1.7.5028 rev893"||version=="1.7.5028 rev893 (64-bit)"||Regex.IsMatch(version,@"^1\.7\.5028\s+rev893\b"),"Expected Linux 1.7.5028 rev893, found "+version);
            using var entry=ModuleDefinition.ReadModule(FileAt("RimWorld.dll"));
            Check(entry.Assembly.Name.Version==new Version(1,7,5028,893) && entry.EntryPoint?.FullName=="System.Int32 RimWorldWaylith.Program::Main(System.String[])" &&
                entry.EntryPoint.MetadataToken.ToUInt32()==0x0600004a && new FileInfo(FileAt("RimWorld.dll")).Length==298496,"Target entry mismatch");
            Check(Directory.Exists(FileAt("Data/Core")) && File.Exists(FileAt("Assets.zip")),"Missing Data/Core or Assets.zip");
            var temp=output+".partial-"+Guid.NewGuid().ToString("N");
            Directory.CreateDirectory(temp);
            foreach(var n in new[]{"Version.txt","Assets.zip","RimWorld.runtimeconfig.json","RimWorld.deps.json"}){
                Regular(FileAt(n));File.Copy(FileAt(n),Path.Combine(temp,n));
            }
            Tree(FileAt("Data/Core"),Path.Combine(temp,"Data/Core"));
            var changes=new List<string>();
            var libs=new List<string>();
            var framework=Framework(Path.Combine(AppContext.BaseDirectory,"framework"));
            foreach(var item in framework){
                var name=Path.GetFileName(item);
                File.Copy(item,Path.Combine(temp,name));libs.Add(name);
            }
            Console.WriteLine($"Verified and staged {framework.Length} runtime libraries");
            foreach(var file in Directory.GetFiles(src,"*.dll").OrderBy(x=>x,StringComparer.Ordinal)){
                Regular(file);string name=Path.GetFileName(file);
                if(name.Equals("System.Private.CoreLib.dll",StringComparison.OrdinalIgnoreCase) ||
                   libs.Contains(name,StringComparer.OrdinalIgnoreCase))continue;
                Check(Regex.IsMatch(name,@"^[A-Za-z0-9_.+-]{1,127}\.dll$"),"Unexpected file name "+name);
                try{using var m=ModuleDefinition.ReadModule(file);if(m.Assembly==null||!m.Attributes.HasFlag(ModuleAttributes.ILOnly)){Console.WriteLine("Skipped mixed image "+name);continue;}}
                catch(BadImageFormatException){Console.WriteLine("Skipped native image "+name);continue;}
                Check(new FileInfo(file).Length<=64*1024*1024,"Image too large "+name);
                var staged=Path.Combine(temp,name);
                File.Copy(file,staged);
                try{if(ConvertImage(staged))changes.Add("AnyCPU "+name);}
                catch(InvalidDataException ex) when(name!="RimWorld.dll"){
                    Console.WriteLine("Excluded "+ex.Message);changes.Add("Excluded "+ex.Message);File.Delete(staged);continue;
                }
                libs.Add(name);
            }
            Check(libs.Contains("RimWorld.dll"),"Entry missing");
            Check(libs.Count>0 && libs.Count<=512,"Assembly count");
            string status="VI adapter staged";
            using(var vk=ModuleDefinition.ReadModule(FileAt("Brutal.Vulkan.dll")))Handles(vk);
            try{Adapt(temp);}
            catch(Exception ex) when(ex is InvalidOperationException or InvalidDataException or AssemblyResolutionException or NotSupportedException){
                status="Graphics unchanged, adapter mismatch: "+ex.Message;
                foreach(var file in Directory.GetFiles(temp,"*.stage"))File.Delete(file);
            }
            Console.WriteLine(status);
            Check(status=="VI adapter staged",status);
            File.Copy(Path.Combine(AppContext.BaseDirectory,Maps53),Path.Combine(temp,Maps53));
            libs.Add(Maps53);
            Redirect53(temp,"Waylith.dll");
            var log=new List<string>{status};log.AddRange(changes);
            var lines=new List<string>();
            foreach(string name in libs){
                var path=Path.Combine(temp,name);
                using var m=ModuleDefinition.ReadModule(path);
                int count=m.GetTypes().Sum(t=>t.Methods.Count);
                lines.Add($"{Hash(path)} {new FileInfo(path).Length} {count} {name}");
                foreach(var reference in m.AssemblyReferences)
                    if(reference.Name!="System.Private.CoreLib" && !libs.Contains(reference.Name+".dll"))
                        log.Add($"Absent direct file: {name} -> {reference.Name}");
                foreach(var method in m.GetTypes().SelectMany(t=>t.Methods).Where(x=>x.IsPInvokeImpl && x.PInvokeInfo!=null))
                    log.Add($"Import {name} {method.PInvokeInfo.Module.Name} {method.PInvokeInfo.EntryPoint}");
            }
            File.WriteAllLines(Path.Combine(temp,"compatibility.txt"),log);
            File.WriteAllLines(Path.Combine(temp,"assemblies.sha256"),lines);
            Directory.Move(temp,output);
            var delta=Path.Combine(Path.GetFullPath(args[1]),"Alpha053-update","waylith-alpha030-game");
            Directory.CreateDirectory(delta);
            foreach(var item53 in new[]{"Waylith.dll",Maps53,"assemblies.sha256"})
                File.Copy(Path.Combine(output,item53),Path.Combine(delta,item53));
            Console.WriteLine($"Staged {libs.Count} managed files at {output}. Check compatibility.txt. No game launch verified.");
            return 0;
        }catch(Exception e){Console.Error.WriteLine(e.Message);return 1;}
    }
}
