namespace Brutal.SlangApi {public static class Slang { public static string GetBuildTagString()=>throw new System.Exception();}}
namespace Waylith.Rendering {
 public class RuntimeShaderCompiler {
   class Key {public static string Get()=>Brutal.SlangApi.Slang.GetBuildTagString();}
   public static int Main()=>Key.Get()=="2026.99"?0:1;
 }
}