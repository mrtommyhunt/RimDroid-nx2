using Verse;
namespace RimWorld {
 public class ExpansionDef {public int BackgroundImage=>42; public string LabelCap=>"ok";public bool active;}
 class UI_BackgroundMain {public int overrideBGImage;public int fades; public void SetupExpansionFadeData()=>fades++;}
 static class MainMenuDrawer {
 static UI_BackgroundMain BackgroundMain {get;}=new();
 static T RandomElement<T>(IEnumerable<T> s)=>s.First();
 static int end;static bool any;
 static void Init(){
 any=Array.Empty<string>().Any();
 if(Prefs.RandomBackgroundImage)BackgroundMain.overrideBGImage=RandomElement(ModLister.AllExpansions.Where(x=>x.active)).BackgroundImage;
 else BackgroundMain.overrideBGImage=Prefs.BackgroundImageExpansion.BackgroundImage;
 BackgroundMain.SetupExpansionFadeData();end++;
 }
 static int Main(){
 Init();if(Dialog_Options.DoUIOptions()!="random")return 1;
 Prefs.RandomBackgroundImage=true;Init();
 var d=new ExpansionDef();ModLister.AllExpansions.Add(d);Init();
 if(end!=3||BackgroundMain.fades!=0)return 2;
 d.active=true;Init();Prefs.RandomBackgroundImage=false;Init();
 if(end!=5||BackgroundMain.fades!=2||BackgroundMain.overrideBGImage!=42||Dialog_Options.DoUIOptions()!="ok")return 3;
 return 0;
 }
 }
 class Dialog_Options {public static string DoUIOptions()=>Prefs.RandomBackgroundImage?"random":Prefs.BackgroundImageExpansion.LabelCap;}
}
namespace Verse {
 using RimWorld;
 class GenFilePaths { public static string ContentPath(string s)=>s; }
 class DefDatabase<T>{public static List<T> AllDefsListForReading {get;}=new();}
 class ModLister { public static List<ExpansionDef> AllExpansions=>DefDatabase<ExpansionDef>.AllDefsListForReading; }
 class ModsConfig { public static ExpansionDef LastInstalledExpansion=>ModLister.AllExpansions.FirstOrDefault(); }
 class Prefs { public static bool RandomBackgroundImage;public static ExpansionDef BackgroundImageExpansion=>ModsConfig.LastInstalledExpansion; }
}