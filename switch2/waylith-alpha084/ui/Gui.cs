namespace UnityEngine;
public class Texture{}
public class Texture2D:Texture{public static Texture2D whiteTexture=>new();}
public struct Rect{public float x,y;public Rect(float a,float b,float w,float h){x=a;y=b;}}
public struct Vector2{public float x,y;}
public enum EventType {Other,Repaint}
public class Event{public static Event current{get;set;}=new();public EventType type{get;set;}public Vector2 mousePosition=>new Vector2{x=50,y=30};}
public struct Color{public int n;public static Color black=>new Color{n=1};public static Color white=>new Color{n=2};}
public static class GUI{public static int calls;public static Color color{get;set;}public static void DrawTexture(Rect r,Texture tex){if(r.x<40||r.y<20||color.n==0)throw new Exception();calls++;}}