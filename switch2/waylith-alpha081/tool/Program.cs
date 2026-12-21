// SPDX-License-Identifier: GPL-3.0-or-later
using dnlib.DotNet;
using dnlib.DotNet.Emit;
using dnlib.DotNet.Writer;
using System.Security.Cryptography;
static void Check(bool ok,string msg){if(!ok)throw new InvalidDataException(msg);}
static string Hash(byte[] b)=>Convert.ToHexString(SHA256.HashData(b)).ToLowerInvariant();
try{
 Check(args.Length==3,"Usage: Update81 <SD input folder> <new output> <Linux game directory>");
 var root=Path.GetFullPath(args[0]);var dest=Path.GetFullPath(args[1]);
 const string file="Waylith.dll";
 var bytes=File.ReadAllBytes(Path.Combine(root,file));
 using var m=ModuleDefMD.Load(bytes);
 Check(m.Assembly.Name=="Waylith" && m.IsILOnly && !m.IsStrongNameSigned,"Expected unsigned Waylith IL");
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
 var pack=m.GetTypes().Single(t=>t.FullName=="Waylith.Assets.AssetPack");
 var drop=pack.Methods.Single(x=>x.Name=="DropResidentPages"&&x.HasBody&&x.MethodSig.Params.Count==0);
 var il=drop.Body.Instructions;
 int edits=0;
 for(int i=il.Count-1;i>=0;i--){
   if(il[i].OpCode!=OpCodes.Call||il[i].Operand is not IMethod fn||fn.DeclaringType.FullName!=pack.FullName||!fn.Name.String.Contains("madvise"))continue;
   Console.WriteLine("Advice site "+fn.FullName);
   var sig=fn.MethodSig;
   Check(!sig.HasThis&&sig.Params.Count==3&&sig.Params[0].ElementType is ElementType.I or ElementType.Ptr or ElementType.U &&
      sig.Params[1].ElementType==ElementType.U&&sig.Params[2].ElementType==ElementType.I4&&
      sig.RetType.ElementType==ElementType.I4,"Unsupported advice signature");
   Check(i+1<il.Count&&il[i+1].OpCode==OpCodes.Pop,"Advice result used by caller");
   // Consume only the arguments. Keep branch targets and original result pop.
   il[i].OpCode=OpCodes.Pop;il[i].Operand=null;
   il.Insert(i+1,Instruction.Create(OpCodes.Pop));edits++;
 }
 Check(edits>0,"No supported advice calls");
 drop.Body.SimplifyBranches();drop.Body.OptimizeBranches();
 var opts=new ModuleWriterOptions(m);opts.MetadataOptions.Flags|=MetadataFlags.PreserveAll;
 using var buffer=new MemoryStream();m.Write(buffer,opts);
 var patched=buffer.ToArray();
 using var check=ModuleDefMD.Load(patched);

 var saved=(MethodDef)check.ResolveToken(drop.MDToken.Raw);
 Check(saved.Body.Instructions.Count==il.Count&&!saved.Body.Instructions.Any(i=>i.Operand is IMethod f&&f.Name.String.Contains("madvise")),"Advice rewrite failed");
 foreach(var method in m.GetTypes().SelectMany(t=>t.Methods))
    Check((check.ResolveToken(method.MDToken.Raw) as MethodDef)?.FullName==method.FullName,"Method token changed "+method.FullName);
 var count=check.GetTypes().Sum(x=>x.Methods.Count);
 lines[row]=$"{Hash(patched)} {patched.Length} {count} {file}";
 Check(!Directory.Exists(dest)&&!File.Exists(dest),"Choose a new output folder");
 string temp=dest+".tmp-"+Guid.NewGuid().ToString("N");
 Directory.CreateDirectory(temp);
 try{
    File.WriteAllBytes(Path.Combine(temp,file),patched);
    File.WriteAllLines(Path.Combine(temp,"assemblies.sha256"),lines);
    Directory.Move(temp,dest);
 }finally{if(Directory.Exists(temp))Directory.Delete(temp,true);}
 Console.WriteLine("Alpha081 verified advice removal and method tokens in "+dest);
 return 0;
}catch(Exception e){Console.Error.WriteLine("Alpha081 stopped: "+e.Message);return 1;}