#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import sys,subprocess,shutil
r=Path(sys.argv[1]);here=Path(__file__).resolve().parent
subprocess.check_call([sys.executable,str(here.parent/"waylith-alpha002/adapt.py"),str(r)])
p=r/"src/coreclr/pal/tests/libnx/host/main.cpp"
for name in ("alpha_journal.h","registry_probe.h","jit_probe.h","libnx_threads.h"):
    shutil.copyfile(here/"source"/name,p.parent/name)
# gc_prereq.h copied by alpha002, unchanged.
s=p.read_text()
s=s.replace('if(!code && alphaStage(waylith,"source-built runtime snapshot")) code=WaylithRuntimeSnapshot(waylith);','if(!code) code=alphaStage(waylith,"source-built runtime snapshot")?WaylithRuntimeSnapshot(waylith):1;')
s=s.replace('if(!code && alphaStage(waylith,"GC owned thread prerequisite")) code=WaylithGcPrereq(waylith);','if(!code) code=alphaStage(waylith,"GC owned thread prerequisite")?WaylithGcPrereq(waylith):1;')
anchor='#include "gc_prereq.h"'
assert s.count(anchor)==1
s=s.replace(anchor,anchor+'\n#include "registry_probe.h"\n#include "jit_probe.h"\nextern "C" unsigned PAL_InitializeCoreCLR(const char*, int);\nextern "C" void PAL_TerminateEx(int);')
before='    alphaEnd(waylith, code?"clean exit after preflight failure":"clean exit; runtime gated"); return code;'
assert s.count(before)==1
s=s.replace(before,'''    if(!code) code=alphaStage(waylith,"actual registry rendezvous")?WaylithRegistryProbe(waylith):1;
    if(!code) code=alphaStage(waylith,"exact native JIT staging")?WaylithJitProbe(waylith):1;
    if(!code && argc>0 && argv[0] && alphaStage(waylith,"awaiting user opt-in for actual PAL_InitializeCoreCLR")) {
        consoleInit(nullptr);
        puts("Alpha003 full runtime: Y attempts actual PAL initialization; + exits. No game or managed execution.");
        PadState pad;padConfigureInput(1,HidNpadStyleSet_NpadStandard);padInitializeDefault(&pad);
        bool attempt=false;
        while(appletMainLoop()){padUpdate(&pad);u64 down=padGetButtonsDown(&pad);
            if(down&HidNpadButton_Plus)break;
            if(down&HidNpadButton_Y){attempt=true;break;}
            consoleUpdate(nullptr);
        }
        consoleExit(nullptr);
        if(attempt && alphaStage(waylith,"entering actual PAL_InitializeCoreCLR; dynamic executable allocation stays blocked")){
            output=waylith;
            unsigned result=PAL_InitializeCoreCLR(argv[0],0);
            fprintf(waylith,"Actual PAL_InitializeCoreCLR returned 0x%08x; NOT coreclr_initialize or managed execution.\\n",result);
            if(!result){fprintf(waylith,"ALPHA END: PAL initialized; managed runtime gated; exiting via PAL\\n");alphaSync(waylith);PAL_TerminateEx(0);}
            output=nullptr;alphaEnd(waylith,"PAL init returned error");
            return result?1:0;
        }
    }
'''+before)
p.write_text(s)
subprocess.check_call(["git","-C",str(r),"diff","--check"])
