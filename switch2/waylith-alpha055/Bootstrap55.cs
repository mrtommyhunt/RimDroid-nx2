// SPDX-License-Identifier: GPL-3.0-or-later
using dnlib.DotNet;
using dnlib.DotNet.Emit;
using dnlib.DotNet.Writer;
static class Bootstrap55 {
 static void Check(bool ok,string reason){if(!ok)throw new InvalidDataException(reason);}
 public static void Write(string path,string output){
    using var m=ModuleDefMD.Load(path);
    var boot=m.Find("RimWorldWaylith.Bootstrap",false)?.Methods.SingleOrDefault(x=>x.Name=="Initialize" && x.MethodSig.Params.Count==1 && x.MethodSig.RetType.ElementType==ElementType.Void);
    Check(boot?.HasBody==true,"Missing Bootstrap.Initialize");
    Instruction Site(string name,OpCode op){
        var hits=boot.Body.Instructions.Where(i=>i.OpCode==op && i.Operand is IMethod r && r.Name==name && (name!="Install" || r.DeclaringType.FullName=="RimWorldWaylith.PrepatcherCompat")).ToArray();
        Check(hits.Length==1,"Expected one "+name+" in Bootstrap.Initialize, found "+hits.Length);
        var sig=((IMethod)hits[0].Operand).MethodSig;
        Check(!sig.HasThis && sig.RetType.ElementType==ElementType.Void,"Unexpected callback "+name);
        return hits[0];
    }
    var eager=Site("Install",OpCodes.Call);
    var load=Site("ProcessModAssemblies",OpCodes.Ldftn);
    var tick=Site("ApplyPendingAtFrameBoundary",OpCodes.Ldftn);
    var setup=(IMethod)eager.Operand;
    var process=(IMethod)load.Operand;
    var poll=(IMethod)tick.Operand;
    Check(setup.MethodSig.Params.Count==0 && process.DeclaringType.FullName==setup.DeclaringType.FullName &&
          poll.MethodSig.Params.Count==0 && process.MethodSig.Params.Count==1 &&
          process.MethodSig.Params[0].FullName=="System.Collections.Generic.IReadOnlyList`1<System.Reflection.Assembly>","Unsupported mod callback shape");
    var list=(GenericInstSig)process.MethodSig.Params[0];
    var c=m.CorLibTypes;
    var shim=new TypeDefUser("WaylithPort","DeferredMods55",c.Object.TypeDefOrRef){
        Attributes=TypeAttributes.Abstract|TypeAttributes.Sealed|TypeAttributes.NotPublic};
    m.Types.Add(shim);
    var flag=new FieldDefUser("Loaded",new FieldSig(c.Boolean),FieldAttributes.Static|FieldAttributes.Private);
    shim.Fields.Add(flag);
    var collection=new TypeRefUser(m,"System.Collections.Generic","IReadOnlyCollection`1",list.GenericType.TypeDefOrRef.DefinitionAssembly as AssemblyRef ?? c.AssemblyRef);
    var closed=new TypeSpecUser(new GenericInstSig(new ClassSig(collection),list.GenericArguments[0]));
    var size=new MemberRefUser(m,"get_Count",MethodSig.CreateInstance(c.Int32),closed);
    foreach(var site in new[]{tick,load}){
        bool bind=site==load;
        var sig=bind?MethodSig.CreateStatic(c.Void,list):MethodSig.CreateStatic(c.Void);
        var h=new MethodDefUser(bind?"BindIfPresent":"PollIfLoaded",sig,MethodAttributes.Static|MethodAttributes.Assembly){Body=new CilBody()};
        shim.Methods.Add(h);
        var il=h.Body.Instructions;
        var done=Instruction.Create(OpCodes.Ret);
        if(bind){
            il.Add(Instruction.Create(OpCodes.Ldarg_0));il.Add(Instruction.Create(OpCodes.Brfalse,done));
            il.Add(Instruction.Create(OpCodes.Ldarg_0));il.Add(Instruction.Create(OpCodes.Callvirt,size));
            il.Add(Instruction.Create(OpCodes.Brfalse,done));
            il.Add(Instruction.Create(OpCodes.Ldarg_0));il.Add(Instruction.Create(OpCodes.Call,process));
            il.Add(Instruction.Create(OpCodes.Ldc_I4_1));il.Add(Instruction.Create(OpCodes.Stsfld,flag));
        }else{
            il.Add(Instruction.Create(OpCodes.Ldsfld,flag));il.Add(Instruction.Create(OpCodes.Brfalse,done));
            il.Add(Instruction.Create(OpCodes.Call,poll));
        }
        il.Add(done);site.Operand=h;
    }
    eager.OpCode=OpCodes.Nop;eager.Operand=null;
    var options=new ModuleWriterOptions(m);
    options.MetadataOptions.Flags|=MetadataFlags.PreserveAll;
    m.Write(output,options);
    Console.WriteLine("Alpha055b deferred mod startup, original nonempty callback retained");
 }
}