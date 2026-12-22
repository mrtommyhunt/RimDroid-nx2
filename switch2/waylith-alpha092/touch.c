// SPDX-License-Identifier: GPL-3.0-or-later
#include <switch.h>
#include "cal91.h"
#define PATH92 "sdmc:/switch/waylith-alpha030-game/touch92.txt"
static void mark92(u32 *p,u32 stride,int x,int y,u32 color){
 for(int j=-26;j<=26;j++)for(int i=-26;i<=26;i++){
   if((unsigned)(x+i)>=1280 || (unsigned)(y+j)>=720)continue;
   int d=i*i+j*j;
   if((d>=400&&d<=576)||(d<=256&&(i*i<=2||j*j<=2)))p[(y+j)*stride+x+i]=color;
 }
}
int main(void){
 PadState pad;
 padConfigureInput(1,HidNpadStyleSet_NpadStandard);
 padInitializeDefault(&pad);hidInitializeTouchScreen();
 Framebuffer fb;
 if(R_FAILED(framebufferCreate(&fb,nwindowGetDefault(),1280,720,PIXEL_FORMAT_RGBA_8888,2)))return 1;
 if(R_FAILED(framebufferMakeLinear(&fb))){framebufferClose(&fb);return 1;}
 Cal91 cal={0};Cursor84 c={0};
 int ready=0,done=0;
 while(appletMainLoop()){
    padUpdate(&pad);
    u64 down=padGetButtonsDown(&pad);
    if(down&(HidNpadButton_B|HidNpadButton_Plus))break;
    HidTouchScreenState t={0};
    int touch=hidGetTouchScreenStates(&t,1)>0 && t.count>0;
    int x=touch?(int)t.touches[0].x:0,y=touch?(int)t.touches[0].y:0;
    if(down&HidNpadButton_X){ready=done=0;cal.phase=cal.chord=0;}
    if(!ready&&!touch){ready=1;cal.phase=1;}
    if(ready&&!done && calibrate91(&cal,0,0,touch,x,y,&c)==2){
        FILE *out=fopen(PATH92,"w");
        done=-1;
        if(out){
            int n=fprintf(out,"%d %d %d %d\n",cal.map.x0,cal.map.y0,cal.map.x1,cal.map.y1);
            if(fclose(out)==0 && n>0)done=1;
        }
    }
    if(done && touch){
        c.x=axis91(x,cal.map.x0,cal.map.x1,160,1279);
        c.y=axis91(y,cal.map.y0,cal.map.y1,90,719);
    }
    u32 stride=0;u32* p=framebufferBegin(&fb,&stride);
    if(p && stride>=1280*4){
        stride/=4;
        for(unsigned row=0;row<720;row++)for(unsigned col=0;col<1280;col++)
            p[row*stride+col]=done<0?0xff161658:done?0xff33290b:0xff21160e;
        if(ready)mark92(p,stride,(int)c.x,(int)c.y,done<0?0xff4444ff:done?0xff78ff46:0xff28d3ff);
    }
    framebufferEnd(&fb);
    if(!p)break;
 }
 framebufferClose(&fb);
 return 0;
}
