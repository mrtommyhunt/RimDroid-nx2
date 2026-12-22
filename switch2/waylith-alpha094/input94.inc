
#include <switch.h>
#define GRID93 "sdmc:/switch/waylith-alpha030-game/aim93.txt"
#define PATH91 "sdmc:/switch/waylith-alpha030-game/touch92.txt"
uint64_t WaylithPoll84(void){
 static Cal91 cal;
 static Grid93 grid,draft;
 static unsigned step,hasGrid,blocked;
 static uint64_t previous;
 static uint64_t feedback;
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
   FILE *saved=fopen(GRID93,"r");
   if(saved){
     unsigned i=0;
     for(;i<4;i++)if(fscanf(saved,"%4d %4d",&grid.p[i].x,&grid.p[i].y)!=2)break;
     hasGrid=i==4 && valid93(grid);
     fclose(saved);
     if(hasGrid)WaylithStartupTrace("Alpha093 game correction loaded");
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
 const uint64_t combo=HidNpadButton_L|HidNpadButton_R|HidNpadButton_X;
 uint64_t down=h&~previous,last=previous;previous=h;
 if(!step && (h&combo)==combo && (last&combo)!=combo){
   unsigned mode=(atomic_load(&mode93)+1)&3;
   atomic_store(&mode93,mode);
   atomic_store(&aim92,10+mode);feedback=now;
   WaylithStartupTrace(mode==0?"Alpha093 pace 20":mode==1?"Alpha093 pace 30":mode==2?"Alpha093 pace 60":"Alpha093 pace open");
 }
 if(!step && !blocked && c.armed && !touch && !c.previous && (h&sticks)==sticks && (last&sticks)!=sticks){
   step=1;draft=grid;
   if(!hasGrid)for(int k=0;k<4;k++)draft.p[k]=goal93(k);
   Pt93 p=hasGrid?grid.p[0]:goal93(0);c.x=p.x;c.y=p.y;
 }
 if(blocked){
   if(!touch && !bits)blocked=0;
   return sample84(&c,0,0,0,0,0,0,0,0,0);
 }
 if(step){
   atomic_store(&aim92,step);
   if(down&HidNpadButton_B){
     step=0;blocked=1;atomic_store(&aim92,0);
   }else if((down&HidNpadButton_A)&&!touch){
     Grid93 candidate=draft;
     candidate.p[step-1]=(Pt93){(int)c.x,(int)c.y};
     char note94[128];
     int valid=valid93(candidate);
     snprintf(note94,sizeof note94,"Alpha094 corner=%u x=%d y=%d valid=%d",step,(int)c.x,(int)c.y,valid);
     WaylithStartupTrace(note94);
     if(!valid){
       Pt93 restore=draft.p[step-1];c.x=restore.x;c.y=restore.y;
       return sample84(&c,0,0,0,0,0,0,0,0,0);
     }
     draft=candidate;
     if(step<4){
       Pt93 p=hasGrid?grid.p[step]:goal93(step);c.x=p.x;c.y=p.y;
       ++step;atomic_store(&aim92,step);
     }else{
       int ok=0;
       if(valid93(draft)){
         grid=draft;hasGrid=1;
         FILE *out=fopen(GRID93,"w");
         if(out){
           int good=1;
           for(int i=0;i<4;i++)if(fprintf(out,"%d %d\n",grid.p[i].x,grid.p[i].y)<0)good=0;
           ok=fclose(out)==0&&good;
         }
       }
       WaylithStartupTrace(ok?"Alpha094 correction saved":"Alpha094 file write failed; using session correction");
       atomic_store(&aim92,ok?5:6);feedback=now;step=0;blocked=1;c.x=640;c.y=360;
     }
   }
   return sample84(&c,r.x,r.y,l.x,l.y,0,0,0,0,down&HidNpadButton_A?0:dt*0.4f);
 }
 if(feedback && armTicksToNs(now-feedback)>2500000000ULL){atomic_store(&aim92,0);feedback=0;}
 if(touch && valid91(cal.map)){
   x=axis91(x,cal.map.x0,cal.map.x1,160,1279);
   y=axis91(y,cal.map.y0,cal.map.y1,90,719);
 }
 if(touch && hasGrid){Pt93 p=map93(grid,x,y);x=p.x;y=p.y;}
 unsigned before=c.previous;
 uint64_t result=sample84(&c,r.x,r.y,l.x,l.y,bits,touch,x,y,dt);
 if(remaining&&before!=c.previous){
   char line[120];snprintf(line,sizeof line,"Alpha085 input buttons=%u touch=%d x=%d y=%d",c.previous,touch,x,y);
   WaylithStartupTrace(line);remaining--;
 }
 return result;
}
