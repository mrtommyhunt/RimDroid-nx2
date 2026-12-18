#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Initialize the real CoreCLR GS cookie in its own linker-verified data page."""
from pathlib import Path
import sys,subprocess
r=Path(sys.argv[1]); here=Path(__file__).resolve().parent
subprocess.check_call([sys.executable,str(here.parent/"waylith-alpha006/adapt.py"),str(r)])
def once(s,old,new):
    assert s.count(old)==1,old
    return s.replace(old,new)
def edit(path,fn):
    p=r/path; p.write_text(fn(p.read_text()))
# Audit every direct source reference to the cookie symbol before changes.
refs=subprocess.check_output(["git","-C",str(r),"grep","-n","-w","s_gsCookie","--","src/coreclr"],text=True)
allowed={"src/coreclr/vm/vars.cpp","src/coreclr/vm/vars.hpp","src/coreclr/inc/dacvars.h"}
assert {line.split(":",1)[0] for line in refs.splitlines()} <= allowed,refs
print(refs)
def header(s):
    a='extern "C" RAW_KEYWORD(volatile) READONLY_ATTR const GSCookie s_gsCookie;'
    b='inline\nGSCookie * GetProcessGSCookiePtr() { return  const_cast<GSCookie *>(&s_gsCookie); }'
    # Keep the external symbol and its address (also used by DAC) at offset zero.
    s=once(s,a+'\n\n'+b,'''#if defined(TARGET_LIBNX) && defined(TARGET_ARM64)
struct alignas(4096) WaylithGSCookiePage
{
    GSCookie cookie;
    BYTE reserved[4096 - sizeof(GSCookie)];
};
static_assert(sizeof(GSCookie)==8, "ARM64 cookie size");
static_assert(sizeof(WaylithGSCookiePage)==4096 && alignof(WaylithGSCookiePage)==4096, "cookie owns a full page");
extern "C" RAW_KEYWORD(volatile) WaylithGSCookiePage s_gsCookie;
inline GSCookie * GetProcessGSCookiePtr() { return const_cast<GSCookie *>(&s_gsCookie.cookie); }
#else
'''+a+'\n\n'+b+'\n#endif')
    a='inline\nGSCookie GetProcessGSCookie() { return *(RAW_KEYWORD(volatile) GSCookie *)(&s_gsCookie); }'
    return once(s,a,'''#if defined(TARGET_LIBNX) && defined(TARGET_ARM64) && !defined(DACCESS_COMPILE)
inline GSCookie GetProcessGSCookie() { return s_gsCookie.cookie; }
#else
'''+a+'\n#endif')
edit("src/coreclr/vm/vars.hpp",header)
edit("src/coreclr/vm/vars.cpp",lambda s:once(s,
    'extern "C" RAW_KEYWORD(volatile) const GSCookie s_gsCookie = 0;',
    '''#if defined(TARGET_LIBNX) && defined(TARGET_ARM64)
extern "C" {
    RAW_KEYWORD(volatile) WaylithGSCookiePage s_gsCookie __attribute__((section(".data.waylith_gscookie"))) = {};
}
#else
extern "C" RAW_KEYWORD(volatile) const GSCookie s_gsCookie = 0;
#endif'''))
def startup(s):
    a='    volatile GSCookie * pGSCookiePtr = GetProcessGSCookiePtr();'
    s=once(s,a,'''#if defined(TARGET_LIBNX) && defined(TARGET_ARM64)
    // Only the dedicated page, at the actual s_gsCookie symbol, is eligible.
    // Never widen permission of the original read-only segment.
    if (WaylithStartupTrace) WaylithStartupTrace("EE stack cookie: dedicated non-executable page");
    if (!WaylithInitializeGSCookie ||
        (void*)GetProcessGSCookiePtr() != (void*)&s_gsCookie ||
        WaylithInitializeGSCookie(GetProcessGSCookiePtr(),sizeof(s_gsCookie)) != 0 ||
        GetProcessGSCookie() == 0)
    {
        if (WaylithStartupTrace) WaylithStartupTrace("BLOCKED: secure cookie creation or RO protection failed");
        abort();
    }
    if (WaylithStartupTrace) WaylithStartupTrace("EE stack cookie initialized and sealed RO PASS");
#else
'''+a)
    a='    if(!ClrVirtualProtect((LPVOID)pGSCookiePtr, sizeof(GSCookie), oldProtection, &oldProtection))\n    {\n        ThrowLastError();\n    }'
    s=once(s,a,a+'\n#endif')
    a='extern "C" void WaylithStartupTrace(const char*) __attribute__((weak));'
    return once(s,a,a+'\n#if defined(TARGET_LIBNX) && defined(TARGET_ARM64)\nextern "C" int WaylithInitializeGSCookie(void*,size_t) __attribute__((weak));\n#endif')
edit("src/coreclr/vm/ceemain.cpp",startup)
def mapper(s):
    assert 'waylith-alpha006-fixtures/' in s
    return s.replace('waylith-alpha006-fixtures/','waylith-alpha007-fixtures/')+'\n'+(here/"source/cookie.inc").read_text()
edit("src/coreclr/pal/src/map/libnx/mapping.cpp",mapper)
edit("src/coreclr/pal/tests/libnx/host/main.cpp",lambda s:s.replace("Alpha006","Alpha007").replace("alpha006","alpha007"))
edit("src/coreclr/pal/tests/libnx/host/alpha_journal.h",lambda s:once(s,"Boot: Waylith alpha006 timestamp=","Boot: Waylith alpha007 timestamp="))
s=(r/"src/coreclr/utilcode/executableallocator.cpp").read_text()
for name in ("Commit executable","MapRW","AllocateThunksFromTemplate"):
    assert s.count('WaylithStopExecutable("BLOCKED: ExecutableAllocator::'+name+'");')==1
assert "Waylith: unowned protection change blocked" in (r/"src/coreclr/pal/src/map/libnx/virtual.cpp").read_text()
subprocess.check_call(["git","-C",str(r),"diff","--check"])
