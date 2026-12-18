#!/usr/bin/env python3
from pathlib import Path
import subprocess, sys
here=Path(__file__).resolve().parent
prior=here.parent/"waylith-v009"
subprocess.check_call([sys.executable,str(prior/"generate_mapper.py")])
s=(prior/"source/generated_mapping.cpp").read_text()
def once(old,new):
    global s
    assert s.count(old)==1,old
    s=s.replace(old,new)
anchor="static void* rdMapOwnedFixture(void* addr,size_t size,int protection,int flags,int fd,off_t offset){"
once(anchor,'''#include <switch/crypto/sha256.h>
static bool alphaKnownRuntime(const void* data,size_t size){
 const char* want=size==5167104?"9a9655d008bd3fc36ce68f174e6fe950469e047728d38795465d599bfa40173f":
                  size==4608?"ca9bbf4d539a7032a7d66290d7ffcb93e6f93f6e8864acc8dade210af8ed38b3":nullptr;
 if(!want)return false;
 unsigned char digest[32];sha256CalculateHash(digest,data,size);
 char h[65];for(unsigned i=0;i<32;i++)snprintf(h+2*i,3,"%02x",(unsigned)digest[i]);
 return !strcmp(h,want);
}
'''+anchor)
once('(u64)offset>WAYLITH_FIXTURE_SIZE||size>WAYLITH_FIXTURE_SIZE-(u64)offset)return fail(EINVAL);','false)return fail(EINVAL);')
once('if(!S_ISREG(st.st_mode)||st.st_size!=(off_t)WAYLITH_FIXTURE_SIZE)return fail(ENOTSUP);','''if(!S_ISREG(st.st_mode)||st.st_size<=0)return fail(ENOTSUP);
 size_t bytes=(size_t)st.st_size;
 if(bytes!=WAYLITH_FIXTURE_SIZE&&bytes!=5167104&&bytes!=4608)return fail(ENOTSUP);
 if((u64)offset>bytes||size>bytes-(u64)offset)return fail(EINVAL);''')
once('auto* all=static_cast<unsigned char*>(malloc(WAYLITH_FIXTURE_SIZE));','auto* all=static_cast<unsigned char*>(malloc(bytes));')
once('ssize_t got=rdFsdevPreadOwned(fd,all,WAYLITH_FIXTURE_SIZE,0);','ssize_t got=rdFsdevPreadOwned(fd,all,bytes,0);')
once('if(got!=(ssize_t)WAYLITH_FIXTURE_SIZE||hashBytes(all,WAYLITH_FIXTURE_SIZE)!=WAYLITH_FIXTURE_FNV||!validPe(all,WAYLITH_FIXTURE_SIZE)){','''if(got!=(ssize_t)bytes||!validPe(all,bytes)||
    !((bytes==WAYLITH_FIXTURE_SIZE&&hashBytes(all,bytes)==WAYLITH_FIXTURE_FNV)||alphaKnownRuntime(all,bytes))){''')
(here/"source/generated_mapping.cpp").write_text(s+"\n"+(here/"source/runtime_snapshot.inc").read_text())
