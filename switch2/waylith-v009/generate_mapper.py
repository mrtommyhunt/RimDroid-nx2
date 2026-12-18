#!/usr/bin/env python3
from pathlib import Path
here=Path(__file__).resolve().parent
prior=here.parent/"waylith-v006/source/mapping.cpp"
mapper=prior.read_text()
anchor="void* NativeMap(void* addr,size_t size,int protection,int flags,int fd,off_t offset){"
assert mapper.count(anchor)==1
mapper=mapper.replace(anchor,"static void* rdMapOwnedFixture(void*,size_t,int,int,int,off_t);\n"+anchor+"\n if(!(flags&MapAnonymous)&&fd>=0)return rdMapOwnedFixture(addr,size,protection,flags,fd,offset);")
snapshot=(here.parent/"waylith-v008/source/file_mapping.inc").read_text().replace("waylith-v008/","waylith-v009/")
(here/"source/generated_mapping.cpp").write_text(mapper+"\n"+snapshot+"\n"+(here/"source/descriptor_mapping.inc").read_text()+"\n"+(here/"source/sync.inc").read_text())
