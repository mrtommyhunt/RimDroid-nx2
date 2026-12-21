namespace Verse;
class ExpansionDef {}
class ModLister{
 static ExpansionDef value;
 static ExpansionDef LastInstalledExpansion=>value;
 static ExpansionDef BackgroundImageExpansion=>LastInstalledExpansion;
 static void RebuildModList(){value=new ExpansionDef();}
 static int Main(){
   if(BackgroundImageExpansion!=null)return 1;
   RebuildModList();
   return BackgroundImageExpansion==value?0:2;
 }
}