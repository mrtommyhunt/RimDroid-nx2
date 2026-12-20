// SPDX-License-Identifier: GPL-3.0-or-later
using Mono.Cecil;
static partial class Prepare {
    const string Maps53="Waylith.ReadOnlyMaps.dll";
    static void Redirect53(string root,string name){
        var file=Path.Combine(root,name);
        using var resolver=StagedResolver(root);
        if(name=="Sample.dll")resolver.AddSearchDirectory(Path.GetDirectoryName(typeof(object).Assembly.Location)!);
        using var shim=OpenImage(Path.Combine(root,Maps53),resolver);
        using(var m=OpenImage(file,resolver)){
            var dep=m.AssemblyReferences.Single(x=>x.Name=="System.IO.MemoryMappedFiles");
            var refs=m.GetMemberReferences().OfType<MethodReference>().Where(x=>x.DeclaringType.Scope==dep).ToArray();
            Check(refs.Any(x=>x.Name=="CreateFromFile") && refs.Any(x=>x.Name=="CreateViewAccessor"),"No asset mapping calls in "+name);
            foreach(var call in refs.Where(x=>x.Name=="CreateFromFile" || x.Name=="CreateViewAccessor" || x.Name=="get_SafeMemoryMappedViewHandle")){
                var type=shim.GetType(call.DeclaringType.FullName);
                Check(type!=null && type.Methods.Any(x=>x.FullName==call.FullName),"Unsupported mapping ABI "+call.FullName);
            }
            var target=AssemblyNameReference.Parse(shim.Assembly.Name.FullName);
            m.AssemblyReferences.Add(target);
            foreach(var t in m.GetTypeReferences().Where(t=>t.Scope==dep).ToArray()){
                Check(shim.GetType(t.FullName)!=null,"Unsupported mapping type "+t.FullName);
                t.Scope=target;
            }
            m.Write(file+".53");
            using var revised=OpenImage(file+".53",resolver);
            Check(revised.GetMemberReferences().OfType<MethodReference>().Any(x=>x.Name=="CreateFromFile" && x.DeclaringType.Scope.Name=="Waylith.ReadOnlyMaps"),"Asset redirection failed");
            foreach(var t in m.GetTypes())foreach(var method in t.Methods)
                Check((revised.LookupToken(method.MetadataToken) as MethodDefinition)?.FullName==method.FullName,"Method order changed");
        }
        File.Move(file+".53",file,true);
        Console.WriteLine("Alpha053 read-only asset mapping staged for "+name);
    }
}