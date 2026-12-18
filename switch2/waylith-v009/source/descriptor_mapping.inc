// SPDX-License-Identifier: GPL-3.0-or-later
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
extern "C" ssize_t rdFsdevPreadOwned(int,void*,size_t,off_t);
// The real NativeMap path accepts only the exact synthetic assembly, read-only.
// Generic shared mappings, writes, executable images and arbitrary paths stay blocked.
static void* rdMapOwnedFixture(void* addr,size_t size,int protection,int flags,int fd,off_t offset){
 size_t n;
 if(addr||protection!=MapRead||(flags!=MapPrivate&&flags!=MapShared))return fail(ENOTSUP);
 if(offset<0||((u64)offset&(P-1))||!rounded(size,n)||
    (u64)offset>WAYLITH_FIXTURE_SIZE||size>WAYLITH_FIXTURE_SIZE-(u64)offset)return fail(EINVAL);
 struct stat st{};
 if(fstat(fd,&st)!=0)return MapFailed;
 if(!S_ISREG(st.st_mode)||st.st_size!=(off_t)WAYLITH_FIXTURE_SIZE)return fail(ENOTSUP);
 auto* all=static_cast<unsigned char*>(malloc(WAYLITH_FIXTURE_SIZE));
 if(!all)return fail(ENOMEM);
 ssize_t got=rdFsdevPreadOwned(fd,all,WAYLITH_FIXTURE_SIZE,0);
 if(got!=(ssize_t)WAYLITH_FIXTURE_SIZE||hashBytes(all,WAYLITH_FIXTURE_SIZE)!=WAYLITH_FIXTURE_FNV||!validPe(all,WAYLITH_FIXTURE_SIZE)){
  free(all);return fail(EIO);
 }
 auto* data=static_cast<unsigned char*>(calloc(1,n));
 if(!data){free(all);return fail(ENOMEM);}
 memcpy(data,all+offset,size);free(all);
 Lock lock;Record* r=reserve(n);
 if(!r){free(data);return fail(ENOMEM);}
 KaihenJitImageRange range{0,n,Perm_R,0};
 bool good=commit(*r,data,&range,1,MapRead,false);free(data);
 if(!good){int e=errno;release(*r);return fail(e);}
 return r->base;
}
extern "C" int WaylithDescriptorSmoke(FILE* out){
 if(!out)return 1;
 auto report=[out](const char* s,bool ok){fprintf(out,"%s: %s\n",s,ok?"PASS":"FAIL");fflush(out);return ok;};
 int fd=open("sdmc:/switch/waylith-v009/WaylithFixture.dll",O_RDONLY);
 if(!report("Original descriptor open",fd>=0))return 1;
 int duplicate=dup(fd);
 if(!report("Descriptor duplicate",duplicate>=0)){close(fd);return 1;}
 bool ok=true;
 ok&=report("Set shared cursor",lseek(fd,123,SEEK_SET)==123);
 unsigned char mz[2]{};
 ok&=report("Driver offset read",rdFsdevPreadOwned(duplicate,mz,2,0)==2&&mz[0]=='M'&&mz[1]=='Z');
 ok&=report("Original and duplicate cursor unchanged",lseek(fd,0,SEEK_CUR)==123&&lseek(duplicate,0,SEEK_CUR)==123);
 ok&=report("Original descriptor close",close(fd)==0);
 ok&=report("Descriptor write mapping rejected",NativeMap(nullptr,P,MapRead|MapWrite,MapShared,duplicate,0)==MapFailed);
 ok&=report("Descriptor executable mapping rejected",NativeMap(nullptr,P,MapRead|MapExecute,MapPrivate,duplicate,0)==MapFailed);
 ok&=report("Unaligned descriptor mapping rejected",NativeMap(nullptr,1,MapRead,MapPrivate,duplicate,1)==MapFailed);
 void* b=NativeMap(nullptr,WAYLITH_FIXTURE_SIZE,MapRead,MapShared,duplicate,0);
 bool mapped=report("PAL NativeMap FILE_MAP_READ flags",b!=MapFailed);
 ok&=report("Duplicate cursor still unchanged",lseek(duplicate,0,SEEK_CUR)==123);
 size_t tailLen=WAYLITH_FIXTURE_SIZE-P;
 void* tail=NativeMap(nullptr,tailLen,MapRead,MapPrivate,duplicate,P);
 ok&=report("PAL exact descriptor offset mapping",tail!=MapFailed);
 ok&=report("Duplicate close",close(duplicate)==0);
 if(mapped){
  size_t n=(WAYLITH_FIXTURE_SIZE+P-1)&~(P-1);
  ok&=report("Read-only view after descriptor closed",query(b,n,Perm_R)&&hashBytes((unsigned char*)b,WAYLITH_FIXTURE_SIZE)==WAYLITH_FIXTURE_FNV);
  ok&=report("Descriptor view zero padding",allZero((unsigned char*)b+WAYLITH_FIXTURE_SIZE,n-WAYLITH_FIXTURE_SIZE));
  ok&=report("Descriptor writable alias rejected",NativeAcquireWritableView(b,n)==nullptr);
  ok&=report("Descriptor RX promotion rejected",NativeProtect(b,n,MapRead|MapExecute)==-1);
  if(tail!=MapFailed)ok&=report("Descriptor offset bytes after close",memcmp(tail,(unsigned char*)b+P,tailLen)==0);
  ok&=report("Descriptor whole unmap",NativeUnmap(b,WAYLITH_FIXTURE_SIZE)==0);
 }else ok=false;
 if(tail!=MapFailed)ok&=report("Offset whole unmap",NativeUnmap(tail,tailLen)==0);
 return ok?0:1;
}
