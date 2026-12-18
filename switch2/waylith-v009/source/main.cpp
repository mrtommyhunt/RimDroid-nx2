// SPDX-License-Identifier: GPL-3.0-or-later
#include <switch.h>
#include <cstdio>
#include <ctime>
#include <unistd.h>
extern "C" int WaylithPalSmoke(FILE*);
extern "C" int WaylithThreadSmoke(FILE*);
extern "C" int WaylithFileSmoke(FILE*);
extern "C" int WaylithDescriptorSmoke(FILE*);
extern "C" int WaylithSyncSmoke(FILE*);
int main(){
 consoleInit(nullptr);FILE* f=fopen("sdmc:/rimdroid-nx2-waylith.log","a");
 if(f){fprintf(f,"\n----- Boot: Waylith v0.0.9 timestamp=%lld -----\n",(long long)time(nullptr));fflush(f);}
 puts("Waylith v0.0.9 PAL descriptor and native synchronization tests. A: run once; +: exit.");
 if(!f)puts("Log unavailable; tests disabled.");
 PadState pad;padConfigureInput(1,HidNpadStyleSet_NpadStandard);padInitializeDefault(&pad);
 bool ran=false;
 while(appletMainLoop()){padUpdate(&pad);u64 down=padGetButtonsDown(&pad);if(down&HidNpadButton_Plus)break;
  if(f&&!ran&&(down&HidNpadButton_A)){ran=true;int r=WaylithPalSmoke(f); int t=WaylithThreadSmoke(f); int a=WaylithFileSmoke(f); fprintf(f,"PAL assembly snapshot: %s (data only)\n",a?"FAIL":"PASS"); fprintf(f,"PAL threading diagnostic: %s (native only)\n",t?"FAIL":"PASS");
   int d=WaylithDescriptorSmoke(f); int s=WaylithSyncSmoke(f);
   fprintf(f,"PAL descriptor snapshot: %s (data only)\nNative synchronization diagnostic: %s (not GC/JIT proof)\n",d?"FAIL":"PASS",s?"FAIL":"PASS");
   fprintf(f,"PAL diagnostic: %s\nCORECLR BLOCKED: no runtime initialization, general descriptor semantics, GC suspension or dynamic executable publication.\nNo managed code executed.\n",r?"FAIL":"PASS");fflush(f);fsync(fileno(f));printf("Mapper: %s; thread: %s; DLL: %s; descriptor: %s; sync: %s. Press +.\n",r?"FAIL":"PASS",t?"FAIL":"PASS",a?"FAIL":"PASS",d?"FAIL":"PASS",s?"FAIL":"PASS");}
  consoleUpdate(nullptr);
 }
 if(f){fputs("Diagnostics exit requested\n",f);fflush(f);fsync(fileno(f));fclose(f);}consoleExit(nullptr);return 0;
}
