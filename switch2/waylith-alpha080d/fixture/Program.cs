#if CONTRACT
namespace Waylith.Rendering { public interface IPrefetchedAsset {long Bytes {get;} void Release();} }
#else
namespace Waylith.Rendering { public interface IPrefetchedAsset:System.IDisposable {object Materialize();} }
#endif
namespace Waylith.Audio {public interface IAudioSound {}}
namespace UnityStubs.Internal {public static class AudioBackendAccess { public static object Backend => throw new System.InvalidOperationException("No audio backend is active"); }}
namespace UnityEngine {
 public class Object {public string name {get;set;}}
 public class AudioClip:Object {
#if WRAPPED || CONTRACT
   private readonly record struct Opened(object Backend);
   private static Opened Open(string path,bool imported)=>new Opened(UnityStubs.Internal.AudioBackendAccess.Backend);
   private AudioClip(Waylith.Audio.IAudioSound sound){throw new System.Exception();}
   private AudioClip(Opened opened,string path){throw new System.Exception();}
   public static AudioClip Load(string path,bool imported)=>new AudioClip(Open(path,imported),path);
   public static Waylith.Rendering.IPrefetchedAsset OpenForPrefetch(string path){
     var o=Open(path,true);throw new System.Exception(o.ToString());
   }
#else
   private AudioClip(object backend,int id){throw new System.Exception();}
   public static AudioClip Open(string path,bool imported)=>new AudioClip(UnityStubs.Internal.AudioBackendAccess.Backend,42);
#endif
   public float length=>throw new System.Exception();
   public int samples=>0;
 }
 public class AudioSource {public void Play(){throw new System.Exception();}public bool isPlaying=>true;}
 class Program{static int Main(){
    var a=new AudioSource();
    for(int i=0;i<300;i++){
#if WRAPPED || CONTRACT
      var c=AudioClip.Load("sample",true);
#if CONTRACT
      var pref=AudioClip.OpenForPrefetch("second");
      if(pref.Bytes!=0L)return 4;
      pref.Release();pref.Release();
      if(pref.Bytes!=0L)return 5;
#else
      using var pref=AudioClip.OpenForPrefetch("second");
      if(pref.Materialize() is not AudioClip other||other.name!="second"||other.samples!=48000)return 3;
#endif
#else
      var c=AudioClip.Open("sample",true);
#endif
      if(c.name!="sample"||c.length!=1||c.samples!=48000)return 1;
      a.Play();if(a.isPlaying)return 2;
    }
    return 0;
 }}
}