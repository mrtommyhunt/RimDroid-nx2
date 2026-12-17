// SPDX-License-Identifier: GPL-3.0-or-later
// Bounded replacement for CoreCLR PAL mapnative.h on Ounce. Immutable fixtures only.
#include "pal/mapnative.h"
#include <switch.h>
#include <kaihen.h>
#include <switch/arm/cache.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
namespace {
constexpr size_t P=4096, MAX=16*1024*1024;
struct Record { void* base; void* backing; size_t size; VirtmemReservation* token; int prot; bool mixed; };
Record slots[32]{}; size_t total=0; Mutex mutex{};
struct Lock { Lock(){mutexLock(&mutex);} ~Lock(){mutexUnlock(&mutex);} };
int err(int e){errno=e;return -1;}
void* fail(int e){errno=e;return MapFailed;}
[[noreturn]] void poison(){fputs("PAL ownership uncertain; process exit\n",stderr);fflush(nullptr);svcExitProcess();abort();}
bool rounded(size_t s,size_t& n){if(!s||s>MAX)return false;n=(s+P-1)&~(P-1);return true;}
bool query(const void* addr,size_t n,u32 perm,bool heap=false,bool empty=false){
 uintptr_t a=(uintptr_t)addr;if(!a||!n||n>UINTPTR_MAX-a)return false;uintptr_t end=a+n;
 while(a<end){MemoryInfo m{};u32 pi=0;
  if(R_FAILED(svcQueryMemory(&m,&pi,a))||m.addr>a||a-m.addr>=m.size)return false;
  if(empty?m.type!=MemType_Unmapped:(m.perm!=perm||(heap?(m.type!=MemType_Heap||m.attr!=0):m.type==MemType_Unmapped)))return false;
  size_t span=m.size-(a-m.addr);a+=span<end-a?span:end-a;
 }return true;
}
Record* find(const void* a,size_t n){uintptr_t p=(uintptr_t)a;for(auto& r:slots){uintptr_t b=(uintptr_t)r.base;if(b&&p>=b&&p-b<r.size&&n<=r.size-(p-b))return &r;}return nullptr;}
Record* exact(const void* a,size_t n){auto* r=find(a,n);return r&&r->base==a&&r->size==n?r:nullptr;}
Record* reserve(size_t n){
 if(n>MAX-total)return nullptr;
 for(auto& r:slots)if(!r.base){
  virtmemLock();void* b=virtmemFindCodeMemory(n,P);auto* t=b?virtmemAddReservation(b,n):nullptr;virtmemUnlock();
  if(!t)return nullptr;if(!query(b,n,0,false,true))poison();
  r={b,nullptr,n,t,MapNone,false};total+=n;return &r;
 }return nullptr;
}
void release(Record& r){if(r.backing||!query(r.base,r.size,0,false,true))poison();virtmemLock();virtmemRemoveReservation(r.token);virtmemUnlock();total-=r.size;r={};}
void unmap(Record& r){
 if(r.backing){if(R_FAILED(kaihenUnmapJitImage(r.base,r.backing,r.size)))poison();
  if(!query(r.base,r.size,0,false,true)||!query(r.backing,r.size,Perm_Rw,true))poison();
  free(r.backing);r.backing=nullptr;
 }release(r);
}
bool commit(Record& r,const void* init,const KaihenJitImageRange* ranges,size_t count,int prot,bool mixed){
 if(r.backing||!query(r.base,r.size,0,false,true)){errno=EBUSY;return false;}
 void* b=aligned_alloc(P,r.size);if(!b){errno=ENOMEM;return false;}
 if(!query(b,r.size,Perm_Rw,true)){free(b);errno=ENOTSUP;return false;}
 if(init)memcpy(b,init,r.size);else memset(b,0,r.size);armDCacheFlush(b,r.size);
 Result rc=kaihenMapJitImage(r.base,b,r.size,ranges,count);
 if(R_FAILED(rc)){
  if(!query(r.base,r.size,0,false,true)||!query(b,r.size,Perm_Rw,true))poison();
  free(b);errno=ENOTSUP;return false;
 }
 for(size_t i=0;i<count;i++)if(!query((char*)r.base+ranges[i].offset,ranges[i].size,ranges[i].permission)){
  if(R_FAILED(kaihenUnmapJitImage(r.base,b,r.size))||!query(r.base,r.size,0,false,true)||!query(b,r.size,Perm_Rw,true))poison();
  free(b);errno=ENOTSUP;return false;
 }
 r.backing=b;r.prot=prot;r.mixed=mixed;return true;
}
}
void* NativeMap(void* addr,size_t size,int protection,int flags,int fd,off_t offset){
 size_t n;if(!rounded(size,n))return fail(EINVAL);
 constexpr int base=MapPrivate|MapAnonymous;
 if(flags!=base&&flags!=(base|MapFixed))return fail(ENOTSUP);
 if(fd!=-1||offset!=0)return fail(EINVAL);
 if(protection!=MapNone&&protection!=MapRead&&protection!=(MapRead|MapWrite))return fail(ENOTSUP);
 bool fixed=(flags&MapFixed)!=0;if(fixed!=bool(addr))return fail(ENOTSUP);
 Lock lock;Record* r=fixed?exact(addr,n):reserve(n);
 if(!r)return fail(fixed?EINVAL:ENOMEM);if(r->backing)return fail(EBUSY);
 if(protection==MapNone)return r->base;
 KaihenJitImageRange range{0,n,(u32)(protection==MapRead?Perm_R:Perm_Rw),0};
 if(!commit(*r,nullptr,&range,1,protection,false)){int e=errno;if(!fixed)release(*r);return fail(e);}return r->base;
}
int NativeUnmap(void* addr,size_t size){size_t n;if(!rounded(size,n))return err(EINVAL);Lock lock;auto* r=exact(addr,n);if(!r)return err(ENOTSUP);unmap(*r);return 0;}
int NativeReleaseImageReservation(const void* addr){Lock lock;auto* r=find(addr,1);if(!r)return 0;if(r->backing||r->base!=addr)return err(ENOTSUP);release(*r);return 0;}
int NativeProtect(void* addr,size_t size,int prot){size_t n;if(!rounded(size,n)||((uintptr_t)addr&(P-1)))return err(EINVAL);Lock lock;auto* r=find(addr,n);if(!r)return err(ENOENT);if(!r->backing||r->mixed||r->prot!=prot)return err(ENOTSUP);return query(addr,n,prot==MapRead?Perm_R:Perm_Rw)?0:err(EIO);}
void* NativeAcquireWritableView(void*,size_t){errno=ENOTSUP;return nullptr;}
void NativeReleaseWritableView(void* addr){if(addr)poison();}
int NativeDiscard(void* addr,size_t size){Lock lock;auto* r=find(addr,size);return size&&r&&r->backing&&!r->mixed?0:err(ENOTSUP);}
extern "C" int WaylithPalSmoke(FILE* out){
 if(!out)return 1;
 auto report=[out](const char* s,bool ok){fprintf(out,"%s: %s\n",s,ok?"PASS":"FAIL");fflush(out);return ok;};
 constexpr int base=MapPrivate|MapAnonymous;bool ok=true;
 void* p=NativeMap(nullptr,P*2,MapNone,base,-1,0);
 if(!report("PAL reserve",p!=MapFailed))return 1;
 if(!report("PAL exact fixed commit",NativeMap(p,P*2,MapRead|MapWrite,base|MapFixed,-1,0)==p)){NativeUnmap(p,P*2);return 1;}
 auto* w=(volatile uint32_t*)p;w[0]=42;w[P/4]=43;
 ok&=report("PAL RW readback",w[0]==42&&w[P/4]==43);
 ok&=report("PAL same-permission no-op",NativeProtect(p,P,MapRead|MapWrite)==0);
 ok&=report("PAL RX mutation rejected",NativeProtect(p,P,MapRead|MapExecute)==-1);
 ok&=report("PAL partial unmap rejected",NativeUnmap(p,P)==-1);
 ok&=report("PAL writable alias rejected",NativeAcquireWritableView(p,P)==nullptr);
 ok&=report("PAL mapping intact",w[0]==42&&w[P/4]==43);
 ok&=report("PAL whole unmap",NativeUnmap(p,P*2)==0);
 ok&=report("PAL generic RX rejected",NativeMap(nullptr,P,MapRead|MapExecute,base,-1,0)==MapFailed);
 ok&=report("PAL file map rejected",NativeMap(nullptr,P,MapRead,MapPrivate,0,0)==MapFailed);
 uint8_t image[P*3]{};const uint32_t code[]={0x18010000u,0xd65f03c0u};uint32_t v=42,mark=0x52444e58;
 memcpy(image,code,sizeof code);memcpy(image+P,&mark,4);memcpy(image+P*2,&v,4);
 Lock lock;auto* r=reserve(sizeof image);if(!report("PAL mixed image reserve",r!=nullptr))return 1;
 const KaihenJitImageRange ranges[]={{0,P,Perm_Rx,0},{P,P,Perm_R,0},{P*2,P,Perm_Rw,0}};
 if(!report("PAL mixed image map",commit(*r,image,ranges,3,MapNone,true))){release(*r);return 1;}
 uint8_t* dest=(uint8_t*)r->base;uint32_t actual=0;memcpy(&actual,dest+P,4);
 bool bytes=actual==mark&&memcmp(dest,code,sizeof code)==0;ok&=report("PAL image bytes",bytes);
 if(bytes){armICacheInvalidate(dest,sizeof code);fputs("Calling immutable NATIVE fixture\n",out);fflush(out);
  auto fn=reinterpret_cast<int(*)()>(dest);int a=fn();*(volatile uint32_t*)(dest+P*2)=43;int b=fn();
  fprintf(out,"Native values=%d,%d expected 42,43\n",a,b);fflush(out);ok&=report("PAL native relative data",a==42&&b==43);}
 unmap(*r);ok&=report("PAL mixed image whole unmap",true);
 return ok?0:1;
}
