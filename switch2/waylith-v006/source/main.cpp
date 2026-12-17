// SPDX-License-Identifier: GPL-3.0-or-later
#include <switch.h>
#include <cstdio>
#include <ctime>
#include <unistd.h>
extern "C" int WaylithPalSmoke(FILE*);
int main(){
 consoleInit(nullptr);FILE* f=fopen("sdmc:/rimdroid-nx2-waylith.log","a");
 if(f){fprintf(f,"\n----- Boot: Waylith v0.0.6 timestamp=%lld -----\n",(long long)time(nullptr));fflush(f);}
 puts("Waylith v0.0.6 actual PAL mapper test. A: run once; +: exit.");
 if(!f)puts("Log unavailable; tests disabled.");
 PadState pad;padConfigureInput(1,HidNpadStyleSet_NpadStandard);padInitializeDefault(&pad);
 bool ran=false;
 while(appletMainLoop()){padUpdate(&pad);u64 down=padGetButtonsDown(&pad);if(down&HidNpadButton_Plus)break;
  if(f&&!ran&&(down&HidNpadButton_A)){ran=true;int r=WaylithPalSmoke(f);
   fprintf(f,"PAL diagnostic: %s\nCORECLR BLOCKED: no runtime initialization, file mapping or dynamic executable publication.\nNo managed code executed.\n",r?"FAIL":"PASS");fflush(f);fsync(fileno(f));printf("PAL diagnostic: %s. Press +.\n",r?"FAIL":"PASS");}
  consoleUpdate(nullptr);
 }
 if(f){fputs("Diagnostics exit requested\n",f);fflush(f);fsync(fileno(f));fclose(f);}consoleExit(nullptr);return 0;
}
