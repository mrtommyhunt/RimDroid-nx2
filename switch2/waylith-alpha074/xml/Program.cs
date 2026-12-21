// SPDX-License-Identifier: GPL-3.0-or-later
using dnlib.DotNet;
using dnlib.DotNet.Writer;
using System.Security.Cryptography;
static void Check(bool ok,string msg){if(!ok)throw new InvalidDataException(msg);}
static string Hash(byte[] b)=>Convert.ToHexString(SHA256.HashData(b)).ToLowerInvariant();
const string shim="Waylith.ReadOnlyMaps", origin="System.IO.MemoryMappedFiles";
try{
 bool test=args.Length==3 && args[0]=="--test";
 Check(args.Length==2||test,"Usage: Update74 <input folder> <new output folder>");
 var root=Path.GetFullPath(args[^2]);var dest=Path.GetFullPath(args[^1]);
 var file=test?"Sample.dll":"Assembly-CSharp.dll";
 byte[] Read(string name)=>File.ReadAllBytes(Path.Combine(root,name));
 var bytes=Read(file);var maps=Read(shim+".dll");
 using var m=ModuleDefMD.Load(bytes);using var helper=ModuleDefMD.Load(maps);
 Check(helper.Assembly.Name==shim && m.Assembly.Name==Path.GetFileNameWithoutExtension(file),"Incorrect input assemblies");
 Check(m.IsILOnly&&!m.IsStrongNameSigned,"Expected unsigned IL");
 var lines=test?Array.Empty<string>():File.ReadAllLines(Path.Combine(root,"assemblies.sha256"));
 int Verify(string name,byte[] data){
    int index=Enumerable.Range(0,lines.Length).Single(i=>lines[i].EndsWith(" "+name,StringComparison.Ordinal));
    var parts=lines[index].Split(' ',StringSplitOptions.RemoveEmptyEntries);
    Check(parts.Length==4&&parts[0].Equals(Hash(data),StringComparison.OrdinalIgnoreCase)&&parts[1]==data.Length.ToString(),"Manifest mismatch for "+name);
    return index;
 }
 int row=-1;
 if(!test){
    row=Verify(file,bytes);Verify(shim+".dll",maps);
    Check(m.GetTypes().Any(t=>t.FullName=="Verse.MemoryMappedFileSpanWrapper"&&t.Methods.Any(x=>x.Name=="OpenExistingMmf")),"Unexpected XML loader");
 }
 var dep=m.GetAssemblyRefs().Single(x=>x.Name==origin);
 var refs=m.GetTypeRefs().Where(t=>t.ResolutionScope==dep).ToList();
 Check(refs.Any(t=>t.Name=="MemoryMappedFile"),"Missing mapper");
 foreach(var t in refs){
    var type=helper.GetTypes().SingleOrDefault(x=>x.FullName==t.FullName);
    Check(type!=null,"Unsupported mapping type "+t.FullName);
    foreach(var call in m.GetMemberRefs().Where(x=>x.Class==t && x.IsMethodRef)){
        Check(type.Methods.Any(y=>y.FullName==call.FullName) ||
              (t.Name=="MemoryMappedViewAccessor" && (call.Name=="Dispose"||call.Name=="get_Capacity")) ||
              (t.Name=="SafeMemoryMappedViewHandle" && (call.Name=="AcquirePointer"||call.Name=="ReleasePointer"||call.Name=="DangerousGetHandle")),
              "Unsupported mapping call "+call.FullName);
    }
 }
 dep.Name=helper.Assembly.Name;dep.Version=helper.Assembly.Version;
 dep.PublicKeyOrToken=new PublicKeyToken();dep.Attributes=(AssemblyAttributes)0;
 var opts=new ModuleWriterOptions(m);opts.MetadataOptions.Flags|=MetadataFlags.PreserveAll;
 using var buffer=new MemoryStream();m.Write(buffer,opts);
 var patched=buffer.ToArray();
 using var check=ModuleDefMD.Load(patched);
 Check(check.GetAssemblyRefs().Any(x=>x.Name==shim)&&!check.GetAssemblyRefs().Any(x=>x.Name==origin),"Reference verification failed");
 foreach(var method in m.GetTypes().SelectMany(t=>t.Methods))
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
 Console.WriteLine("Alpha074 verified read-only map redirect and method tokens in "+dest);
 return 0;
}catch(Exception e){Console.Error.WriteLine("Alpha074 stopped: "+e.Message);return 1;}