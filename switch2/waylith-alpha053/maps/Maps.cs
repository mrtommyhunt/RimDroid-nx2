// SPDX-License-Identifier: GPL-3.0-or-later
using System;
using System.IO;
using System.Runtime.InteropServices;
using Microsoft.Win32.SafeHandles;
namespace Microsoft.Win32.SafeHandles {
 public sealed class SafeMemoryMappedViewHandle : SafeBuffer {
    internal unsafe SafeMemoryMappedViewHandle(SafeFileHandle file,long offset,long size):base(true){
        SetHandle(Marshal.AllocHGlobal(checked((nint)size)));
        try {
            Initialize((ulong)size);
            long pos=0;
            while(pos<size){
                int chunk=(int)Math.Min(1024*1024,size-pos);
                int read=RandomAccess.Read(file,new Span<byte>((byte*)handle+pos,chunk),offset+pos);
                if(read<=0)throw new EndOfStreamException("Alpha053 short asset read");
                pos+=read;
            }
        } catch { Dispose();throw; }
    }
    protected override bool ReleaseHandle(){Marshal.FreeHGlobal(handle);return true;}
 }
}
namespace System.IO.MemoryMappedFiles {
 public enum MemoryMappedFileAccess {ReadWrite,Read,Write,CopyOnWrite,ReadExecute,ReadWriteExecute}
 public sealed class MemoryMappedFile : IDisposable {
    readonly SafeFileHandle file;
    readonly long length;
    readonly bool leave;
    FileStream stream;
    bool closed;
    public static MemoryMappedFile CreateFromFile(FileStream fileStream,string mapName,long capacity,MemoryMappedFileAccess access,HandleInheritability inheritability,bool leaveOpen){
        ArgumentNullException.ThrowIfNull(fileStream);
        if(!fileStream.CanRead || !fileStream.CanSeek)throw new ArgumentException("Readable seekable stream required");
        var map=CreateFromFile(fileStream.SafeFileHandle,mapName,capacity,access,inheritability,leaveOpen);
        map.stream=fileStream;
        return map;
    }
    public static MemoryMappedFile CreateFromFile(string path,FileMode mode,string mapName,long capacity,MemoryMappedFileAccess access){
        if(mode!=FileMode.Open || access!=MemoryMappedFileAccess.Read)throw new NotSupportedException("Read-only open required");
        var f=File.OpenRead(path);
        try{return CreateFromFile(f,mapName,capacity,access,HandleInheritability.None,false);}
        catch{f.Dispose();throw;}
    }
    MemoryMappedFile(SafeFileHandle f,long n,bool keep){file=f;length=n;leave=keep;}
    public static MemoryMappedFile CreateFromFile(SafeFileHandle fileHandle,string mapName,long capacity,MemoryMappedFileAccess access,HandleInheritability inheritability,bool leaveOpen){
        if(access!=MemoryMappedFileAccess.Read || mapName!=null || inheritability!=HandleInheritability.None)
            throw new NotSupportedException("Alpha053 requires anonymous read-only file views");
        long n=RandomAccess.GetLength(fileHandle);
        if(capacity==0)capacity=n;
        if(capacity<=0 || capacity>n)throw new ArgumentOutOfRangeException(nameof(capacity));
        return new MemoryMappedFile(fileHandle,capacity,leaveOpen);
    }
    public MemoryMappedViewAccessor CreateViewAccessor(long offset,long size,MemoryMappedFileAccess access){
        if(closed)throw new ObjectDisposedException(nameof(MemoryMappedFile));
        if(access!=MemoryMappedFileAccess.Read)throw new NotSupportedException("Alpha053 writable view refused");
        if(offset<0 || offset>=length || size<0 || size>length-offset)throw new ArgumentOutOfRangeException();
        if(size==0)size=length-offset;
        if(size>512L*1024*1024)throw new NotSupportedException("Alpha053 view exceeds 512 MiB");
        return new MemoryMappedViewAccessor(file,offset,size);
    }
    public void Dispose(){if(closed)return;closed=true;
        if(!leave){if(stream!=null)stream.Dispose();else file.Dispose();}
        GC.KeepAlive(stream);}
 }
 public sealed class MemoryMappedViewAccessor : UnmanagedMemoryAccessor {
    readonly SafeMemoryMappedViewHandle view;
    internal MemoryMappedViewAccessor(SafeFileHandle file,long offset,long size){
        view=new SafeMemoryMappedViewHandle(file,offset,size);
        try{Initialize(view,0,size,FileAccess.Read);}catch{view.Dispose();throw;}
    }
    public long PointerOffset=>0;
    public SafeMemoryMappedViewHandle SafeMemoryMappedViewHandle=>view;
    protected override void Dispose(bool disposing){base.Dispose(disposing);if(disposing)view?.Dispose();}
 }
}