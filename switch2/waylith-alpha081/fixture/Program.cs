namespace Waylith.Assets;
class AssetPack {
 [System.Runtime.InteropServices.DllImport("libc",EntryPoint="madvise")]
 static extern int madvise(nint addr,nuint length,int advice);
 static int ticks;
 static nint Address(){ticks++;return 0;}
 public void DropResidentPages(){ticks++;madvise(Address(),4096,4);ticks++;}
 static int Main(){new AssetPack().DropResidentPages();return ticks==3?0:1;}
}