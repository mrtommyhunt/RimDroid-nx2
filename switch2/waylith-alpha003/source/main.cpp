// SPDX-License-Identifier: GPL-3.0-or-later
#include <switch.h>
#include "alpha_journal.h"
#include "gc_prereq.h"
#include "registry_probe.h"
#include "jit_probe.h"
extern "C" int WaylithRuntimeSnapshot(FILE*);
extern "C" int WaylithPalSmoke(FILE*);
extern "C" int WaylithThreadSmoke(FILE*);
extern "C" int WaylithFileSmoke(FILE*);
extern "C" int WaylithDescriptorSmoke(FILE*);
extern "C" int WaylithSyncSmoke(FILE*);
int main(){
 consoleInit(nullptr);FILE* f=alphaOpen(alphaLog,"native alpha preflight");
 puts("Waylith alpha003 (v0.0.12). A: native regression; X: game file preflight; Y: actual registry/JIT prerequisites; +: exit.");
 puts("Game execution is gated. Continuous crash-stage log.");
 if(!f)puts("Log unavailable or sync failed: tests disabled.");
 PadState pad;padConfigureInput(1,HidNpadStyleSet_NpadStandard);padInitializeDefault(&pad);
 bool ran=false,checked=false,failed=false,prereq=false;
 while(appletMainLoop()){
  padUpdate(&pad);u64 down=padGetButtonsDown(&pad);if(down&HidNpadButton_Plus)break;
  if(f&&!prereq&&!failed&&(down&HidNpadButton_Y)){
   prereq=true;
   if(!alphaStage(f,"source-built CoreCLR data snapshot")){failed=true;continue;}
   int m=WaylithRuntimeSnapshot(f);
   if(!alphaStage(f,"GC owned thread pause/context/resume prerequisite")){failed=true;continue;}
   int g=WaylithGcPrereq(f);
   if(!alphaStage(f,"actual source-built runtime registry rendezvous")){failed=true;continue;}
   int reg=g?g:WaylithRegistryProbe(f);
   if(!alphaStage(f,"exact-range native JIT staging and reader test")){failed=true;continue;}
   int j=WaylithJitProbe(f);
   fprintf(f,"New registry=%d JIT=%d; no runtime init in native NRO.\n",reg,j);
   fprintf(f,"Runtime prerequisites: snapshot=%d GC pause/context=%d; dynamic JIT still blocked. No runtime initialization or managed invocation.\n",m,g);
   if(!alphaSync(f))failed=true;
   printf("Runtime snapshots %s; GC prerequisite %s. See log for registry/JIT. No managed execution.\n",m?"FAIL":"PASS",g==2?"BLOCKED":g?"FAIL":"PASS");
  }
  if(f&&!checked&&!failed&&(down&HidNpadButton_X)){
    checked=true;int r=alphaGamePreflight(f,gameRoot);
    printf("Owned game preflight %s. Launch gated; press + or A.\n",r?"FAIL":"PASS");}
  if(f&&!ran&&!failed&&(down&HidNpadButton_A)){
   ran=true;
   struct Test{const char* label;int(*fn)(FILE*);};const Test tests[]={{"PAL mapper",WaylithPalSmoke},{"PAL native threads",WaylithThreadSmoke},{"PAL fixture snapshot",WaylithFileSmoke},{"PAL descriptor snapshot",WaylithDescriptorSmoke},{"native cross-core synchronization",WaylithSyncSmoke}};
   for(const auto& t:tests){
    if(!alphaStage(f,t.label)){failed=true;break;}
    int r=t.fn(f);fprintf(f,"Regression %s: %s\n",t.label,r?"FAIL":"PASS");
    if(!alphaSync(f)||r){failed=true;break;}
   }
   if(!failed&&!alphaStage(f,"native regressions complete; game is not running"))failed=true;
   printf("Native regression %s. X: game file preflight; +: exit.\n",failed?"FAIL":"PASS");
  }consoleUpdate(nullptr);
 }
 if(f)alphaEnd(f,failed?"clean exit after regression failure":"clean exit");consoleExit(nullptr);return 0;
}
