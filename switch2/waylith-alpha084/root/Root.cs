using UnityEngine;
namespace Verse;
public class Root{
 public void OnGUI(){}
 static int Main(){var r=new Root();r.OnGUI();if(GUI.calls!=0)return 1;Event.current.type=EventType.Repaint;r.OnGUI();return GUI.calls==4&&GUI.color.n==0?0:2;}
}