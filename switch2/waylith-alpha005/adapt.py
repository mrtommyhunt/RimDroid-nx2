#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Restore only the documented no-allocation template fallback.
Validate real ARM64 code generators through one-shot unpublished-to-VM images."""
from pathlib import Path
import sys,subprocess,shutil
r=Path(sys.argv[1]);here=Path(__file__).resolve().parent
subprocess.check_call([sys.executable,str(here.parent/"waylith-alpha004/adapt.py"),str(r)])
def once(s,old,new):
    assert s.count(old)==1,old
    return s.replace(old,new)
p=r/"src/coreclr/minipal/libnx/doublemapping.cpp"
s=p.read_text()
assert s.count("void* VMToOSInterface::CreateTemplate(void*, size_t, void (*)(uint8_t*, uint8_t*, size_t)) { return nullptr; }")==1
p=r/"src/coreclr/utilcode/executableallocator.cpp"
s=p.read_text()
old='    WaylithStopExecutable("BLOCKED: ExecutableAllocator::CreateTemplate");\n    return VMToOSInterface::CreateTemplate(templateInImage, templateSize, codePageGenerator);'
s=once(s,old,'''    // Pinned libnx implementation is a documented no-allocation NULL fallback.
    // Do not return a real template or hand an executable writer to the VM.
    if (templateSize != 0x4000 || !codePageGenerator)
        WaylithStopExecutable("BLOCKED: unexpected executable template request");
    void* result = VMToOSInterface::CreateTemplate(templateInImage, templateSize, codePageGenerator);
    if (result != nullptr)
        WaylithStopExecutable("BLOCKED: unexpected non-null native template");
    if (WaylithStartupTrace) WaylithStartupTrace("CreateTemplate: upstream null fallback; no mapping or code generation");
    return result;''')
for guard in ['WaylithStopExecutable("BLOCKED: ExecutableAllocator::Commit executable");',
              'WaylithStopExecutable("BLOCKED: ExecutableAllocator::MapRW");',
              'WaylithStopExecutable("BLOCKED: ExecutableAllocator::AllocateThunksFromTemplate");']:
    assert s.count(guard)==1
p.write_text(s)
p=r/"src/coreclr/pal/src/map/libnx/mapping.cpp"
s=p.read_text();assert "waylith-v009/" in s
s=s.replace("waylith-v009/","waylith-alpha005-fixtures/")
s += "\n"+(here/"source/template_probe.inc").read_text()
p.write_text(s)
# Only two pinned call sites have no data callback. Their ARM64 generators
# copy preassembled PC-relative code; no calls into generated code occur.
# The Fixup data generator depends on the final RX address; leave it untested.
for file,cls,anchor in [
    ("callcounting.cpp","CallCountingStub","InitializeLoaderHeapConfig(&s_callCountingHeapConfig, CallCountingStub::CodeSize, (void*)CallCountingStubCodeTemplate, CallCountingStub::GenerateCodePage, NULL);"),
    ("precode.cpp","StubPrecode","InitializeLoaderHeapConfig(&s_stubPrecodeHeapConfig, StubPrecode::CodeSize, (void*)StubPrecodeCodeTemplate, StubPrecode::GenerateCodePage, NULL);")]:
    p=r/"src/coreclr/vm"/file;s=p.read_text()
    # Add the optional native symbol only in the target build, before the audited call.
    old="    "+anchor
    probe='''#if defined(TARGET_LIBNX) && defined(TARGET_ARM64) && !defined(_DEBUG)
    if (!WaylithVerifyTemplate || WaylithVerifyTemplate('''+cls+'''::GenerateCodePage, GetStubCodePageSize(), '''+cls+'''::CodeSize, "'''+cls+'''") != 0)
    {
        if (WaylithStartupTrace) WaylithStartupTrace("BLOCKED: '''+cls+''' template publication validation failed");
        abort();
    }
#endif
'''
    s=once(s,old,probe+old)
    # Both files include common.h exactly once.
    s=once(s,'#include "common.h"','#include "common.h"\n'+'''
#if defined(TARGET_LIBNX) && defined(TARGET_ARM64) && !defined(_DEBUG)
extern "C" int WaylithVerifyTemplate(void (*)(uint8_t*,uint8_t*,size_t),size_t,size_t,const char*) __attribute__((weak));
extern "C" void WaylithStartupTrace(const char*) __attribute__((weak));
#endif
''')
    p.write_text(s)
p=r/"src/coreclr/vm/ceemain.cpp";s=p.read_text()
s=once(s,"        CallCountingManager::StaticInitialize();",
       '        if (WaylithStartupTrace) WaylithStartupTrace("EE call-counting stub configuration");\n        CallCountingManager::StaticInitialize();')
s=once(s,"        FixupPrecode::StaticInitialize();",
       '        if (WaylithStartupTrace) WaylithStartupTrace("EE FixupPrecode configuration (address-dependent data generator not tested)");\n        FixupPrecode::StaticInitialize();')
p.write_text(s)
p=r/"src/coreclr/pal/tests/libnx/host/main.cpp";s=p.read_text().replace("Alpha004","Alpha005").replace("alpha004","alpha005")
s=once(s,'entering guarded coreclr_initialize; dynamic code blocked','entering guarded coreclr_initialize; general executable allocation remains blocked')
p.write_text(s)
p=p.parent/"alpha_journal.h";s=p.read_text();p.write_text(once(s,"Boot: Waylith alpha004 timestamp=","Boot: Waylith alpha005 timestamp="))
subprocess.check_call(["git","-C",str(r),"diff","--check"])
