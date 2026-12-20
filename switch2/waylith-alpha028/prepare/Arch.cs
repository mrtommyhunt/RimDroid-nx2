using System.Reflection.PortableExecutable;
using Mono.Cecil;
using Mono.Cecil.Cil;
using System.Buffers.Binary;
static partial class Prepare {
    static bool Empty(DirectoryEntry e)=>e.RelativeVirtualAddress==0&&e.Size==0;
    static bool ConvertImage(string path,bool inspect=false){
        var bytes=File.ReadAllBytes(path);
        using var reader=new PEReader(new MemoryStream(bytes));
        var h=reader.PEHeaders;
        var pe=h.PEHeader!;
        var cli=h.CorHeader??throw new InvalidDataException("No managed header");
        var name=Path.GetFileName(path);
        var machine=h.CoffHeader.Machine;
        var detail=$"{name} {machine} {pe.Magic} flags={cli.Flags} nativeHeader={cli.ManagedNativeHeaderDirectory.Size}";
        if(inspect||name=="RimWorld.dll")Console.WriteLine(detail);
        Check(Empty(cli.ManagedNativeHeaderDirectory),detail+" ReadyToRun or native image");
        Check((cli.Flags & CorFlags.ILOnly)!=0 && (cli.Flags & (CorFlags.NativeEntryPoint|CorFlags.Requires32Bit|CorFlags.Prefers32Bit))==0,detail+" incompatible flags");
        if(machine==Machine.I386 && pe.Magic==PEMagic.PE32 || machine==Machine.Arm64 && pe.Magic==PEMagic.PE32Plus)return false;
        Check(machine==Machine.Amd64 && pe.Magic==PEMagic.PE32Plus,detail+" unsupported architecture");
        Check(Empty(pe.CertificateTableDirectory)&&Empty(cli.StrongNameSignatureDirectory)&&(cli.Flags&CorFlags.StrongNameSigned)==0,detail+" signed or reserved signature");
        Check(pe.AddressOfEntryPoint==0 && Empty(pe.ExportTableDirectory)&&Empty(pe.ImportTableDirectory)&&Empty(pe.ThreadLocalStorageTableDirectory)&&Empty(pe.ExceptionTableDirectory)&&Empty(cli.VtableFixupsDirectory)&&Empty(cli.ExportAddressTableJumpsDirectory)&&Empty(cli.CodeManagerTableDirectory)&&Empty(pe.DelayImportTableDirectory)&&Empty(pe.ImportAddressTableDirectory)&&pe.CheckSum==0,detail+" native structures or checksum");
        using var module=ModuleDefinition.ReadModule(new MemoryStream(bytes));
        Check(!module.Assembly.Name.HasPublicKey && module.GetTypes().SelectMany(t=>t.Methods).All(x=>!x.IsNative&&!x.IsUnmanaged),detail+" native method or public key");
        if(inspect)return true;
        // Compact the optional header only. Raw sections, metadata tokens and all RVAs stay fixed.
        int o=h.PEHeaderStartOffset;
        Check(h.CoffHeader.SizeOfOptionalHeader==240 && pe.NumberOfRvaAndSizes==16 && o+240+40*h.SectionHeaders.Length<=pe.SizeOfHeaders && h.SectionHeaders.All(x=>x.SizeOfRawData==0||x.PointerToRawData>=pe.SizeOfHeaders),detail+" nonstandard sections");
        var result=(byte[])bytes.Clone();
        void U16(int pos,ushort value)=>BinaryPrimitives.WriteUInt16LittleEndian(result.AsSpan(pos),value);
        void U32(int pos,ulong value)=>BinaryPrimitives.WriteUInt32LittleEndian(result.AsSpan(pos),checked((uint)value));
        U16(o-20,(ushort)Machine.I386);U16(o-4,224);U16(o,(ushort)PEMagic.PE32);
        U32(o+24,0);U32(o+28,pe.ImageBase<=uint.MaxValue?pe.ImageBase:0x00400000UL);
        U32(o+72,pe.SizeOfStackReserve);U32(o+76,pe.SizeOfStackCommit);
        U32(o+80,pe.SizeOfHeapReserve);U32(o+84,pe.SizeOfHeapCommit);
        int end=o+240+40*h.SectionHeaders.Length;
        Array.Copy(bytes,o+104,result,o+88,end-o-104);
        Array.Clear(result,end-16,16);
        using var verify=new PEReader(new MemoryStream(result));
        var v=verify.PEHeaders;
        using var after=ModuleDefinition.ReadModule(new MemoryStream(result));
        Check(v.CoffHeader.Machine==Machine.I386 && v.PEHeader!.Magic==PEMagic.PE32 && v.CorHeader!.Flags==cli.Flags &&
            after.Assembly.Name.FullName==module.Assembly.Name.FullName && after.Mvid==module.Mvid &&
            after.EntryPoint?.MetadataToken.ToUInt32()==module.EntryPoint?.MetadataToken.ToUInt32() &&
            verify.GetMetadata().GetContent().SequenceEqual(reader.GetMetadata().GetContent()) &&
            bytes.AsSpan(pe.SizeOfHeaders).SequenceEqual(result.AsSpan(pe.SizeOfHeaders)),detail+" validation failed");
        File.WriteAllBytes(path,result);
        Console.WriteLine("AnyCPU verified "+name);
        return true;
    }
    static void Handles(ModuleDefinition m){
        foreach(var method in m.GetTypes().SelectMany(t=>t.Methods).Where(x=>x.HasBody))
        foreach(var op in method.Body.Instructions)
            if(op.Operand is FieldReference f && f.Name=="Dll" && f.DeclaringType.FullName=="Brutal.VulkanApi.Vulkan")
                Console.WriteLine($"Handle {method.FullName} IL_{op.Offset:x4} {op.OpCode} -> {op.Next} -> {op.Next?.Next}");
    }
}
