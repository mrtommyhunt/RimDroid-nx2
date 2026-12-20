using System;
using System.IO;
using System.IO.MemoryMappedFiles;
using System.IO.Compression;
using System.Runtime.InteropServices;
class Sample {
 static void Require(bool b){if(!b)throw new Exception("view assertion");}
 static unsafe void Main(){
    string p=Path.Combine(Path.GetTempPath(),Guid.NewGuid().ToString("N")+".zip");
    try{
        using(var zip=ZipFile.Open(p,ZipArchiveMode.Create)){
            using var stream=zip.CreateEntry("demo",CompressionLevel.NoCompression).Open();
            stream.Write(new byte[2200000]);
        }
        var bytes=File.ReadAllBytes(p);
        using(var stream=File.OpenRead(p)){
            stream.Position=17;
            using(var fm=MemoryMappedFile.CreateFromFile(stream,null,0,MemoryMappedFileAccess.Read,HandleInheritability.None,true))
            using(var fv=fm.CreateViewAccessor(0,64,MemoryMappedFileAccess.Read))
                Require(fv.ReadByte(1)==bytes[1] && stream.Position==17);
            Require(stream.CanRead);
            using(var fm=MemoryMappedFile.CreateFromFile(stream,null,0,MemoryMappedFileAccess.Read,HandleInheritability.None,false)){
                using var view=fm.CreateViewAccessor(0,32,MemoryMappedFileAccess.Read);
                Require(view.ReadByte(0)==bytes[0]);
            }
            Require(!stream.CanRead);
        }
        using(var fm=MemoryMappedFile.CreateFromFile(p,FileMode.Open,null,0,MemoryMappedFileAccess.Read))
        using(var view=fm.CreateViewAccessor(0,32,MemoryMappedFileAccess.Read))Require(view.ReadByte(0)==bytes[0]);
        using var f=File.OpenHandle(p);
        using var map=MemoryMappedFile.CreateFromFile(f,null,0,MemoryMappedFileAccess.Read,HandleInheritability.None,true);
        try{map.CreateViewAccessor(0,10,MemoryMappedFileAccess.ReadWrite);throw new Exception();}catch(NotSupportedException){}
        try{map.CreateViewAccessor(1,long.MaxValue,MemoryMappedFileAccess.Read);throw new Exception();}catch(ArgumentOutOfRangeException){}
        using(var part=map.CreateViewAccessor(1,8,MemoryMappedFileAccess.Read))Require(part.ReadByte(0)==bytes[1]);
        using var v=map.CreateViewAccessor(0,0,MemoryMappedFileAccess.Read);
        map.Dispose();Require(!f.IsClosed);f.Dispose();
        var h=v.SafeMemoryMappedViewHandle;
        byte* ptr=null;
        h.AcquirePointer(ref ptr);
        try{
            v.Dispose();
            Require(new ReadOnlySpan<byte>(ptr,bytes.Length).SequenceEqual(bytes));
            using var stream=new UnmanagedMemoryStream(ptr,bytes.Length);
            using var zip=new ZipArchive(stream);
            Require(zip.GetEntry("demo").Length==2200000);
        }finally{h.ReleasePointer();}
        Console.WriteLine("Alpha053 mapped ZIP lifecycle PASS");
    }finally{File.Delete(p);}
 }
}