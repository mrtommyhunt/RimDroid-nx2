# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import sys,subprocess,shutil
here=Path(__file__).resolve().parent
guard='#if defined(TARGET_LIBNX) && defined(TARGET_ARM64) && !defined(DACCESS_COMPILE)\n'
def once(s,a,b):
    if s.count(a)!=1:raise ValueError((a,s.count(a)))
    return s.replace(a,b)
def header(s):
    a='        Stub *Link(LoaderHeap *heap, DWORD flags, const char *stubType);'
    s=once(s,a,a+'\n'+guard+'        Stub *Rd31Link(LoaderHeap*,DWORD,const char*);\n#endif')
    return once(s,'    friend class CheckDuplicatedStructLayouts;',guard+'    friend class StubLinker;\n#endif\n    friend class CheckDuplicatedStructLayouts;')
def prestub(s):
    sites=[x for x in s.splitlines() if 'pstub = sl.Link(' in x and ('"UnboxingStub"' in x or '"InstantiatingStub"' in x)]
    assert len(sites)==4
    for line in sites:
        s=once(s,line,guard+'        if(pMD->GetLoaderAllocator()->IsCollectible())abort();\n'+line.replace('sl.Link(','sl.Rd31Link(')+'\n#else\n'+line+'\n#endif')
    return s
def link(s):
    a='Stub *StubLinker::Link(LoaderHeap *pHeap, DWORD flags, const char *stubType)'
    i=s.index('    BYTE *pCodeRW = (BYTE*)(pStubRW->GetBlob());')
    e=s[i:s.index('    if (!m_fDataOnly)',i)]
    e=once(e,'pStub->GetInstantiatedMethodDesc()', 'pStubRW->GetInstantiatedMethodDesc()')
    e=once(e,'                    CopyMemory(pCodeRW', '''                    if(!rd31::fits(pCodeElem->m_globaloffset,((CodeRun*)pCodeElem)->m_numcodebytes,globalsize))abort();
                    CopyMemory(pCodeRW''')
    e=once(e,'                    int64_t fixupval;', '''                    if(!rd31::fits(pCodeElem->m_globaloffset,pIF->GetSizeOfInstruction(pLabelRef->m_refsize,pLabelRef->m_variationCode),globalsize) ||
                       !rd31::fits(pCodeElem->m_dataoffset,pIF->GetSizeOfData(pLabelRef->m_refsize,pLabelRef->m_variationCode),totalSize-globalsize))abort();
                    int64_t fixupval;''')
    body=(here/'link.inc').read_text().replace('@EMITTER@',e.rstrip())
    return once(s,a,guard+'#include "rd31layout.h"\n'+body+'\n#endif\n'+a)
def mapper(s):
    s='#include "rd31layout.h"\n'+s
    s=once(s,'bool rdPinned(const void* p){','''static rd31::Owned rd31Owned;
bool rdPinned(const void* p){
    if(rd31Owned.has(p))return true;''')
    a='extern "C" bool WaylithOwnsStubBank(void* p){'
    return once(s,a,(here/'mapper.inc').read_text()+'\n'+a)
def bank(s):
    return s+'''
extern "C" void Rd31Gate(){
    Rd15Gate();
    rd12::require(rd12::mine() && rd22Game && rd18.started && rd18.module,
        "BLOCKED: Alpha031 stub outside registered game thread");
}
extern "C" void Rd31Kind(const char* kind){
    Rd31Gate();
    rd12::require(kind && (!strcmp(kind,"UnboxingStub") || !strcmp(kind,"InstantiatingStub")),
        "BLOCKED: Alpha031 unknown stub");
    WaylithStartupTrace(kind);
}
'''
if __name__=='__main__':
    r=Path(sys.argv[1])
    subprocess.check_call([sys.executable,str(here.parent/'waylith-alpha030/adapt.py'),str(r)])
    core=r/'src/coreclr'
    vm=core/'vm'
    pal=core/'pal'
    host=pal/'tests/libnx/host'
    maps=pal/'src/map/libnx'
    for dest in [vm,maps]:shutil.copyfile(here/'layout.h',dest/'rd31layout.h')
    for path,fn in [(vm/'stublink.h',header),(vm/'stublink.cpp',link),(vm/'prestub.cpp',prestub),(maps/'mapping.cpp',mapper),(host/'bank.h',bank)]:
        path.write_text(fn(path.read_text()))
    for path in [*host.glob('*.h'),*host.glob('*.cpp'),maps/'mapping.cpp']:
        s=path.read_text()
        path.write_text(s.replace('waylith-alpha030-fixtures','waylith-alpha031-fixtures').replace('Waylith alpha030','Waylith alpha031').replace('Alpha030 X:','Alpha031 X:'))
    subprocess.check_call(['git','-C',str(r),'diff','--check'])
