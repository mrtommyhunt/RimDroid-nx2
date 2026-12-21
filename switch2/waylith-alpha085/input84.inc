
#include <switch.h>
#include "input84.h"
uint64_t WaylithPoll84(void){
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
 unsigned before=c.previous;
 uint64_t result=sample84(&c,r.x,r.y,l.x,l.y,bits,touch,x,y,dt);
 if(remaining&&before!=c.previous){
   char line[120];snprintf(line,sizeof line,"Alpha085 input buttons=%u touch=%d x=%d y=%d",c.previous,touch,x,y);
   WaylithStartupTrace(line);remaining--;
 }
 return result;
}
