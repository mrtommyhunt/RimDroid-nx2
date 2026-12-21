namespace RimWorld { public class ExpansionDef {public int Value=42;} }
namespace Verse {
 using RimWorld;
 class GenFilePaths { public static string ContentPath(string s)=>s; }
 class DefDatabase<T>{public static List<T> AllDefsListForReading {get;}=new();}
 class ModLister { public static List<ExpansionDef> AllExpansions=>DefDatabase<ExpansionDef>.AllDefsListForReading; }
 class ModsConfig { public static ExpansionDef LastInstalledExpansion=>ModLister.AllExpansions.FirstOrDefault(); }
 class Prefs { public static ExpansionDef BackgroundImageExpansion=>ModsConfig.LastInstalledExpansion; }
 class Menu {
 static int state;
 static void DrawBackground(){state=Prefs.BackgroundImageExpansion.Value;}
 static int Main(){
 DrawBackground();if(state!=0)return 1;
 ModLister.AllExpansions.Add(new ExpansionDef());DrawBackground();if(state!=42)return 2;
 foreach(var p in new[]{"","sdmc:"})if(GenFilePaths.ContentPath(p+"/switch/Data/Core/a")!=p+"/switch/waylith-alpha030-game/Data/Core/a")return 3;
 foreach(var p in new[]{null,"/switch/Database/x","/switch/waylith-alpha030-game/Data/x","/switch/Mods"})if(GenFilePaths.ContentPath(p)!=p)return 4;
 return 0;
 }
 }
}