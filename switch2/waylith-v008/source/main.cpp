// SPDX-License-Identifier: GPL-3.0-or-later
#include <switch.h>
#include <cstdio>
#include <ctime>
#include <unistd.h>
extern "C" int WaylithPalSmoke(FILE*);
extern "C" int WaylithThreadSmoke(FILE*);
extern "C" int WaylithFileSmoke(FILE*);
int main(){
 consoleInit(nullptr);FILE* f=fopen("sdmc:/rimdroid-nx2-waylith.log","a");
 if(f){fprintf(f,"\n----- Boot: Waylith v0.0.8 timestamp=%lld -----\n",(long long)time(nullptr));fflush(f);}
 puts("Waylith v0.0.8 PAL mapping, threading and assembly snapshot tests. A: run once; +: exit.");
 if(!f)puts("Log unavailable; tests disabled.");
 PadState pad;padConfigureInput(1,HidNpadStyleSet_NpadStandard);padInitializeDefault(&pad);
 bool ran=false;
 while(appletMainLoop()){padUpdate(&pad);u64 down=padGetButtonsDown(&pad);if(down&HidNpadButton_Plus)break;
  if(f&&!ran&&(down&HidNpadButton_A)){ran=true;int r=WaylithPalSmoke(f); int t=WaylithThreadSmoke(f); int a=WaylithFileSmoke(f); fprintf(f,"PAL assembly snapshot: %s (data only)\n",a?"FAIL":"PASS"); fprintf(f,"PAL threading diagnostic: %s (native only)\n",t?"FAIL":"PASS");
   fprintf(f,"PAL diagnostic: %s\nCORECLR BLOCKED: no runtime initialization, general descriptor mapping or dynamic executable publication.\nNo managed code executed.\n",r?"FAIL":"PASS");fflush(f);fsync(fileno(f));printf("PAL mapper: %s; threading: %s; assembly: %s. Press +.\n",r?"FAIL":"PASS",t?"FAIL":"PASS",a?"FAIL":"PASS");}
  consoleUpdate(nullptr);
 }
 if(f){fputs("Diagnostics exit requested\n",f);fflush(f);fsync(fileno(f));fclose(f);}consoleExit(nullptr);return 0;
}
