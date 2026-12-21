namespace UnityStubs.Internal {public static class AudioBackendAccess { public static object Backend => throw new System.InvalidOperationException("No audio backend is active"); }}
namespace UnityEngine {
 public class Object {public string name {get;set;}}
 public class AudioClip:Object {
   private AudioClip(object backend,int id){throw new System.Exception();}
   public static AudioClip Open(string path,bool imported)=>new AudioClip(UnityStubs.Internal.AudioBackendAccess.Backend,42);
   public float length=>throw new System.Exception();
   public int samples=>0;
 }
 public class AudioSource {public void Play(){throw new System.Exception();}public bool isPlaying=>true;}
 class Program{static int Main(){
    var a=new AudioSource();
    for(int i=0;i<300;i++){
      var c=AudioClip.Open("sample",true);
      if(c.name!="sample"||c.length!=1||c.samples!=48000)return 1;
      a.Play();if(a.isPlaying)return 2;
    }
    return 0;
 }}
}