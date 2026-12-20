// SPDX-License-Identifier: GPL-3.0-or-later
using Mono.Cecil;
using Mono.Cecil.Cil;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;
static class Check57{
 static void Need(bool ok,string msg){if(!ok)throw new InvalidDataException(msg);}
 static string Hash(string file)=>Convert.ToHexString(SHA256.HashData(File.ReadAllBytes(file))).ToLowerInvariant();
 // Read only a constant string returned by the named x64 ELF export. Never execute game code.
 static string Tag(string file){
    Need(new FileInfo(file).Length<=512L*1024*1024,"Library too large");
    var b=File.ReadAllBytes(file);
    int U(int p)=>BitConverter.ToUInt16(b,p);
    int I(int p)=>BitConverter.ToInt32(b,p);
    int L(int p)=>checked((int)BitConverter.ToUInt64(b,p));
    Need(I(0)==0x464c457f && b[4]==2 && b[5]==1 && U(18)==62 && U(58)==64,"Expected Linux x64 ELF");
    int sections=L(40),n=U(60);
    int Row(int i){Need(i>=0 && i<n,"Invalid ELF section");return checked(sections+64*i);}
    int Offset(int va){
       for(int i=0;i<n;i++){
          int r=Row(i);
          if((I(r+8)&2)==0 || I(r+4)==8)continue;
          int delta=checked(va-L(r+16));
          if(delta>=0 && delta<L(r+32))return checked(L(r+24)+delta);
       }
       throw new InvalidDataException("No ELF address match");
    }
    string Text(int p){int len=0;while(len<128 && b[p+len]!=0)len++;return len==128?"":Encoding.ASCII.GetString(b,p,len);}
    for(int i=0;i<n;i++){
        int r=Row(i);if(I(r+4)!=11 || L(r+56)!=24)continue;
        int names=L(Row(I(r+40))+24),start=L(r+24),end=checked(start+L(r+32));
        for(int p=start;p+24<=end;p+=24){
            if(U(p+6)==0 || Text(checked(names+I(p)))!="spGetBuildTagString")continue;
            int va=L(p+8);
            for(int step=0;step<5;step++){
                int a=Offset(va);
                if(b[a]==0xe9){va=checked(va+5+I(a+1));continue;}
                if((uint)I(a)==0xfa1e0ff3){va+=4;continue;}
                if(b[a]==0x48 && b[a+1]==0x8d && b[a+2]==5 && b[a+7]==0xc3){
                    string tag=Text(Offset(checked(va+7+I(a+3))));
                    Need(Regex.IsMatch(tag,@"^v?20[0-9]{2}\.[0-9]{1,3}([.\-+][A-Za-z0-9.\-]+)?$"),"Unknown compiler tag format");
                    return tag;
                }
                break;
            }
        }
    }
    throw new InvalidDataException("Cannot establish constant spGetBuildTagString from "+Path.GetFileName(file));
 }
 static void Inspect(string root){
    using var img=ModuleDefinition.ReadModule(Path.Combine(root,"Brutal.ImGui.dll"));
    var api=img.GetTypes().SelectMany(t=>t.Methods).Where(x=>x.IsPInvokeImpl && x.PInvokeInfo?.Module.Name=="imgui").ToArray();
    foreach(var (name,args) in new[]{("SetAllocatorFunctions",3),("CreateContext",1),("GetIO",0),("Render",0),("GetDrawData",0),("NewFrame",0),("ImDrawList_AddImage",7)}){
        var fn=api.FirstOrDefault(x=>x.PInvokeInfo.EntryPoint==name);
        Need(fn!=null && fn.Parameters.Count==args,"UI import mismatch: "+name+" args="+fn?.Parameters.Count);
    }
    int checkedSizes=0;
    foreach(var (name,size) in new[]{("ImGuiIO",3064),("ImDrawData",72),("ImDrawVert",20),("ImGuiContext",11320),("ImDrawCmd",72),("ImFontAtlas",736),("ImTextureData",88)}){
       var t=img.GetTypes().FirstOrDefault(t=>t.Name==name && t.IsValueType && t.ClassSize>0);
       if(t==null)continue;
       Need(t.ClassSize==size,$"{name} managed size {t.ClassSize}, expected {size}");checkedSizes++;
    }
    Console.WriteLine($"Alpha057 UI check: 7 import arities, {checkedSizes} explicit layout sizes checked. Other layouts unverified.");
 }
 static void Patch(string src,string dst,string tag){
    using var resolver=new DefaultAssemblyResolver();
    resolver.AddSearchDirectory(Path.GetDirectoryName(src)!);
    resolver.AddSearchDirectory(Path.GetDirectoryName(typeof(object).Assembly.Location)!);
    using var a=ModuleDefinition.ReadModule(src,new ReaderParameters{AssemblyResolver=resolver,InMemory=true});
    var tokens=a.GetTypes().SelectMany(t=>t.Methods).Select(x=>(x.MetadataToken,x.FullName)).ToArray();
    var sites=a.GetTypes().Where(t=>t.FullName.StartsWith("Waylith.Rendering.RuntimeShaderCompiler/")).SelectMany(t=>t.Methods)
        .Where(m=>m.HasBody && m.ReturnType.FullName=="System.String").SelectMany(m=>m.Body.Instructions)
        .Where(i=>i.OpCode==OpCodes.Call && i.Operand is MethodReference f && f.FullName=="System.String Brutal.SlangApi.Slang::GetBuildTagString()" && !f.HasThis).ToArray();
    Need(sites.Length==1,"Unexpected shader cache key query count: "+sites.Length);
    var caller=a.GetTypes().SelectMany(t=>t.Methods).Single(x=>x.HasBody && x.Body.Instructions.Contains(sites[0]));
    using var native=dnlib.DotNet.ModuleDefMD.Load(src);
    var body=native.ResolveMethod(caller.MetadataToken.RID).Body;
    var at=body.Instructions.Single(i=>i.Offset==sites[0].Offset);
    Need(at.OpCode==dnlib.DotNet.Emit.OpCodes.Call && at.Operand is dnlib.DotNet.IMethod method && method.Name=="GetBuildTagString","Compiler call changed");
    at.OpCode=dnlib.DotNet.Emit.OpCodes.Ldstr;at.Operand=tag;
    var options=new dnlib.DotNet.Writer.ModuleWriterOptions(native);
    options.MetadataOptions.Flags|=dnlib.DotNet.Writer.MetadataFlags.PreserveAll;
    native.Write(dst,options);
    using var verify=ModuleDefinition.ReadModule(dst);
    foreach(var (id,name) in tokens)Need((verify.LookupToken(id) as MethodDefinition)?.FullName==name,"Token mismatch: "+name);
 }
 static int Main(string[] args){
    try{
        if(args.Length==4 && args[0]=="--test"){Patch(args[1],args[2],Tag(args[3]));return 0;}
        Need(args.Length==3,"Expected Linux game directory, Alpha055b directory and fresh output directory");
        var game=Path.GetFullPath(args[0]);var root=Path.GetFullPath(args[1]);var dest=Path.GetFullPath(args[2]);
        Inspect(game);
        var files=Directory.EnumerateFiles(game,"*slang*.so*",SearchOption.TopDirectoryOnly).Where(p=>Regex.IsMatch(Path.GetFileName(p),@"^(lib)?slang(-compiler)?\.so(\.[0-9]+)*$")).ToArray();
        Need(files.Length>0,"No matching Slang library at Linux game root");
        var tags=new HashSet<string>();
        foreach(var f in files)try{tags.Add(Tag(f));}catch(Exception e){Console.WriteLine(e.Message);}
        Need(tags.Count==1,"No unique Slang tag. Leave managed files unchanged.");
        var tag=tags.Single();Console.WriteLine("Slang cache tag verified: "+tag);
        var lines=File.ReadAllLines(Path.Combine(root,"assemblies.sha256"));
        int id=Array.FindIndex(lines,l=>l.EndsWith(" Waylith.dll",StringComparison.Ordinal));
        var src=Path.Combine(root,"Waylith.dll");
        using var m=ModuleDefinition.ReadModule(src);
        int count=m.GetTypes().Sum(t=>t.Methods.Count);
        Need(id>=0 && lines[id]==$"{Hash(src)} {new FileInfo(src).Length} {count} Waylith.dll","Alpha055b input manifest mismatch");
        Need(m.AssemblyReferences.Any(r=>r.Name=="Waylith.ReadOnlyMaps"),"Asset reader absent");
        Need(!Directory.Exists(dest),"Choose a new output folder");
        var tmp=dest+".partial-"+Guid.NewGuid().ToString("N");Directory.CreateDirectory(tmp);
        var dst=Path.Combine(tmp,"Waylith.dll");Patch(src,dst,tag);
        lines[id]=$"{Hash(dst)} {new FileInfo(dst).Length} {count} Waylith.dll";
        File.WriteAllLines(Path.Combine(tmp,"assemblies.sha256"),lines);
        Directory.Move(tmp,dest);Console.WriteLine("Alpha057 cache lookup staged in "+dest);
        return 0;
    }catch(Exception e){Console.Error.WriteLine("Alpha057 stopped: "+e.Message);return 1;}
 }
}