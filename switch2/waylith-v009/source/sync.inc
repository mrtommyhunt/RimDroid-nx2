// SPDX-License-Identifier: GPL-3.0-or-later
#include <pthread.h>
namespace {
struct Reader {void* rx; unsigned core; int answer; bool ok;};
void* readPublished(void* arg){
 auto* r=static_cast<Reader*>(arg);
 Handle h=threadGetCurHandle();
 if(R_FAILED(svcSetThreadCoreMask(h,r->core,1u<<r->core)))return r;
 if(svcGetCurrentProcessorNumber()!=r->core)return r;
 if(!query(r->rx,P,Perm_Rx))return r;
 // Entry-side cache synchronization before executing a new immutable image.
 armICacheInvalidate(r->rx,8);
 r->answer=reinterpret_cast<int(*)()>(r->rx)();
 r->ok=r->answer==42;
 return r;
}
}
extern "C" int WaylithSyncSmoke(FILE* out){
 if(!out)return 1;
 auto report=[out](const char* s,bool ok){fprintf(out,"%s: %s\n",s,ok?"PASS":"FAIL");fflush(out);return ok;};
 bool ok=true;
 // An isolated, non-executable heap page; never apply to runtime or foreign mappings.
 auto* page=static_cast<volatile unsigned char*>(aligned_alloc(P,P));
 if(!page)return 1;
 void* ptr=const_cast<unsigned char*>(page);
 if(!query(ptr,P,Perm_Rw,true)){free(ptr);return 1;}
 page[0]=42;page[P-1]=43;
 Result down=svcSetMemoryPermission(ptr,P,Perm_None);
 bool none=R_SUCCEEDED(down)&&query(ptr,P,Perm_None,true);
 fprintf(out,"Owned data page RW->NONE rc=0x%x\n",(unsigned)down);fflush(out);
 ok&=report("Owned data page no-access query",none);
 // Always restore before touching/freeing; abort if ownership or permission uncertain.
 Result up=svcSetMemoryPermission(ptr,P,Perm_Rw);
 if(!R_SUCCEEDED(up)||!query(ptr,P,Perm_Rw,true))poison();
 ok&=report("Owned data page RW restored",page[0]==42&&page[P-1]==43);
 free(ptr);
 // This does not establish process-wide synchronization semantics for GC.
 Handle self=threadGetCurHandle();s32 oldCore=-1;u64 oldMask=0,allowed=0;
 if(R_FAILED(svcGetThreadCoreMask(&oldCore,&oldMask,self))||R_FAILED(svcGetInfo(&allowed,InfoType_CoreMask,CUR_PROCESS_HANDLE,0)))return 1;
 unsigned core=svcGetCurrentProcessorNumber(),other=32;
 if(core>=32||oldMask>UINT32_MAX)return 1;
 for(unsigned i=0;i<32;i++)if(i!=core&&(allowed&(UINT64_C(1)<<i))){other=i;break;}
 if(other==32)return 1;
 if(R_FAILED(svcSetThreadCoreMask(self,core,1u<<core)))return 1;
 bool pinned=svcGetCurrentProcessorNumber()==core;
 Record* rec=nullptr;
 if(pinned){
  unsigned char code[P]{};const uint32_t words[]={0x52800540u,0xd65f03c0u};
  memcpy(code,words,sizeof words);
  Lock lock;rec=reserve(P);
  if(rec){KaihenJitImageRange range{0,P,Perm_Rx,0};
   if(!commit(*rec,code,&range,1,MapNone,true)){release(*rec);rec=nullptr;}}
 }
 ok&=report("One-shot immutable RX image mapped",rec!=nullptr);
 if(rec){
  ok&=report("Published RX writable alias rejected",NativeAcquireWritableView(rec->base,P)==nullptr);
  ok&=report("Published RX rewrite rejected",NativeProtect(rec->base,P,MapRead|MapWrite)==-1);
  Reader reader{rec->base,other,-1,false};
  pthread_t t;pthread_attr_t attrs;int rc=pthread_attr_init(&attrs);
  if(!rc){rc=pthread_attr_setstacksize(&attrs,2*1024*1024);if(!rc)rc=pthread_create(&t,&attrs,readPublished,&reader);pthread_attr_destroy(&attrs);}
  if(!rc){void* ret=nullptr;rc=pthread_join(t,&ret);if(rc)poison();ok&=report("Cross-core native reader joined",ret==&reader&&reader.ok);
   fprintf(out,"Publisher core=%u reader core=%u native returned=%d\n",core,other,reader.answer);fflush(out);}
  else ok&=report("Reader creation",false);
  {Lock lock;unmap(*rec);}
  ok&=report("RX image unmapped only after reader join",true);
 }
 Result restore=svcSetThreadCoreMask(self,oldCore,(u32)oldMask);
 s32 checkCore=-1;u64 checkMask=0;
 if(R_FAILED(restore)||R_FAILED(svcGetThreadCoreMask(&checkCore,&checkMask,self))||checkCore!=oldCore||checkMask!=oldMask)poison();
 ok&=report("Publisher affinity restored",true);
 return ok?0:1;
}
