
#include <switch.h>
#include "cal91.h"
#define PATH91 "sdmc:/switch/waylith-alpha030-game/touch92.txt"
uint64_t WaylithPoll84(void){
 static Cal91 cal;
 static PadState pad84;
 static Cursor84 c;
 static uint64_t prev;
 static int ready,remaining=12;
 if(ready<0)return 640ull|(360ull<<16);
 if(!ready){
   FILE *disable=fopen("sdmc:/switch/waylith-alpha030-game/disable-input84.txt","rb");
   if(disable){
      fclose(disable);ready=-1;
      WaylithStartupTrace("Alpha085 HID disabled by file");
      return 640ull|(360ull<<16);
   }
   FILE *cfg=fopen(PATH91,"r");
   if(cfg){
     Map91 m;
     if(fscanf(cfg,"%4d %4d %4d %4d",&m.x0,&m.y0,&m.x1,&m.y1)==4 && valid91(m)){
       cal.map=m;WaylithStartupTrace("Alpha092 touch calibration loaded");
     }
     fclose(cfg);
   }
   padInitializeDefault(&pad84);hidInitializeTouchScreen();
   ready=1;WaylithStartupTrace("Alpha085 HID poll online");
 }
 padUpdate(&pad84);
 uint64_t now=armGetSystemTick();
 float dt=prev?(float)armTicksToNs(now-prev)*1e-9f:0;prev=now;
 uint64_t h=padGetButtons(&pad84);
 unsigned bits=((h&HidNpadButton_A)?1:0)|((h&HidNpadButton_Y)?2:0)|((h&(HidNpadButton_B|HidNpadButton_Plus))?4:0)|
 ((h&HidNpadButton_ZL)?8:0)|((h&HidNpadButton_ZR)?16:0)|((h&HidNpadButton_Minus)?32:0);
 HidAnalogStickState r=padGetStickPos(&pad84,1),l=padGetStickPos(&pad84,0);
 HidTouchScreenState t={0};
 int touch=hidGetTouchScreenStates(&t,1)>0&&t.count>0;
 int x=touch?(int)t.touches[0].x:0,y=touch?(int)t.touches[0].y:0;
 const uint64_t sticks=HidNpadButton_StickL|HidNpadButton_StickR;
 int phase=calibrate91(&cal,(h&sticks)==sticks,!!(h&HidNpadButton_B),touch,x,y,&c);
 atomic_store(&aim92,cal.phase==1||cal.phase==2?1:cal.phase==3||cal.phase==4?2:0);
 if(phase){
   if(phase==2){
     FILE *out=fopen(PATH91,"w");
     int ok=0;
     if(out){
       int wrote=fprintf(out,"%d %d %d %d\n",cal.map.x0,cal.map.y0,cal.map.x1,cal.map.y1);
       ok=fclose(out)==0 && wrote>0;
     }
     WaylithStartupTrace(ok?"Alpha092 touch calibration saved":"Alpha092 touch calibration session only");
   }
   return sample84(&c,0,0,0,0,0,0,0,0,0);
 }
 if(touch && valid91(cal.map)){
   x=axis91(x,cal.map.x0,cal.map.x1,160,1279);
   y=axis91(y,cal.map.y0,cal.map.y1,90,719);
 }
 unsigned before=c.previous;
 uint64_t result=sample84(&c,r.x,r.y,l.x,l.y,bits,touch,x,y,dt);
 if(remaining&&before!=c.previous){
   char line[120];snprintf(line,sizeof line,"Alpha085 input buttons=%u touch=%d x=%d y=%d",c.previous,touch,x,y);
   WaylithStartupTrace(line);remaining--;
 }
 return result;
}
