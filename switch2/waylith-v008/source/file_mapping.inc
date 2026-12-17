// SPDX-License-Identifier: GPL-3.0-or-later
// The explicit owned fixture path avoids changing any PAL descriptor cursor.
// Included after the unchanged v006 mapper, to reuse its ownership table.
#include <switch/runtime/devices/fs_dev.h>
#include <switch/services/fs.h>
#include "fixture_manifest.h"
namespace {
constexpr const char* fixturePath="/switch/waylith-v008/WaylithFixture.dll";
uint64_t hashBytes(const unsigned char* p,size_t n){
 uint64_t h=UINT64_C(14695981039346656037);
 for(size_t i=0;i<n;i++) {h^=p[i];h*=UINT64_C(1099511628211);}
 return h;
}
bool allZero(const unsigned char* p,size_t n){for(size_t i=0;i<n;i++)if(p[i])return false;return true;}
bool exactFileRead(FsFile& file,s64 off,void* dest,size_t length){
 size_t done=0;
 while(done<length){
  u64 got=0;size_t chunk=length-done;if(chunk>65536)chunk=65536;
  Result rc=fsFileRead(&file,off+static_cast<s64>(done),static_cast<unsigned char*>(dest)+done,chunk,FsReadOption_None,&got);
  if(R_FAILED(rc)||!got||got>chunk){errno=EIO;return false;}
  done+=static_cast<size_t>(got);
 }
 return true;
}
bool validPe(const unsigned char* b,size_t n){
 if(n<64 || b[0]!='M'||b[1]!='Z')return false;
 uint32_t off=0;memcpy(&off,b+0x3c,4);
 return off<=n-4 && memcmp(b+off,"PE\0\0",4)==0;
}
}
// A deliberately narrow snapshot API; no general mmap/pread semantics.
// The fixture must match the package's exact built length and FNV-1a checksum.
void* NativeMapReadOnlyAssembly(const char* path,s64 offset,size_t length,size_t* mappedLength){
 if(!mappedLength)return fail(EINVAL);*mappedLength=0;
 if(!path||strcmp(path,fixturePath)!=0)return fail(ENOTSUP);
 size_t n;
 if(offset<0||((u64)offset&(P-1))||!rounded(length,n))return fail(EINVAL);
 if((u64)offset>WAYLITH_FIXTURE_SIZE||length>WAYLITH_FIXTURE_SIZE-(u64)offset)return fail(EINVAL);
 FsFileSystem* sd=fsdevGetDeviceFileSystem("sdmc");if(!sd)return fail(ENODEV);
 FsFile file{};
 if(R_FAILED(fsFsOpenFile(sd,path,FsOpenMode_Read,&file)))return fail(ENOENT);
 s64 size=0;bool ok=R_SUCCEEDED(fsFileGetSize(&file,&size))&&size==(s64)WAYLITH_FIXTURE_SIZE&&size>0&&(u64)size<=MAX;
 // Read the complete original fixture once, into private owned non-executable data.
 auto* bytes=ok?static_cast<unsigned char*>(calloc(1,(size_t)size)):nullptr;
 if(!bytes)ok=false;
 if(ok)ok=exactFileRead(file,0,bytes,(size_t)size);
 s64 sizeAfter=0;if(ok)ok=R_SUCCEEDED(fsFileGetSize(&file,&sizeAfter))&&sizeAfter==size;
 fsFileClose(&file);
 if(ok)ok=hashBytes(bytes,(size_t)size)==WAYLITH_FIXTURE_FNV&&validPe(bytes,(size_t)size);
 if(!ok){free(bytes);return fail(EIO);}
 // Build an exact-length read-only snapshot, zero padding through page boundary.
 auto* data=static_cast<unsigned char*>(calloc(1,n));if(!data){free(bytes);return fail(ENOMEM);}
 memcpy(data,bytes+offset,length);free(bytes);
 Lock lock;Record* r=reserve(n);
 if(!r){free(data);return fail(ENOMEM);}
 KaihenJitImageRange range{0,n,Perm_R,0};
 bool published=commit(*r,data,&range,1,MapRead,false);free(data);
 if(!published){int e=errno;release(*r);return fail(e);}
 *mappedLength=n;return r->base;
}
extern "C" int WaylithFileSmoke(FILE* out){
 if(!out)return 1;
 auto report=[out](const char* s,bool ok){fprintf(out,"%s: %s\n",s,ok?"PASS":"FAIL");fflush(out);return ok;};
 fprintf(out,"Owned assembly fixture: sdmc:%s bytes=%llu\n",fixturePath,(unsigned long long)WAYLITH_FIXTURE_SIZE);fflush(out);
 bool ok=true;size_t n=0;
 ok&=report("Unapproved path rejected",NativeMapReadOnlyAssembly("/switch/other.dll",0,1,&n)==MapFailed&&n==0);
 ok&=report("Unaligned offset rejected",NativeMapReadOnlyAssembly(fixturePath,1,1,&n)==MapFailed&&n==0);
 ok&=report("Beyond EOF rejected",NativeMapReadOnlyAssembly(fixturePath,0,WAYLITH_FIXTURE_SIZE+1,&n)==MapFailed&&n==0);
 ok&=report("Zero size rejected",NativeMapReadOnlyAssembly(fixturePath,0,0,&n)==MapFailed&&n==0);
 void* base=NativeMapReadOnlyAssembly(fixturePath,0,WAYLITH_FIXTURE_SIZE,&n);
 if(!report("Private assembly data snapshot",base!=MapFailed))return 1;
 auto* b=static_cast<unsigned char*>(base);
 ok&=report("Read-only mapped permissions",query(base,n,Perm_R));
 ok&=report("Original DLL checksum and PE header",hashBytes(b,WAYLITH_FIXTURE_SIZE)==WAYLITH_FIXTURE_FNV&&validPe(b,WAYLITH_FIXTURE_SIZE));
 ok&=report("Zero final page padding",allZero(b+WAYLITH_FIXTURE_SIZE,n-WAYLITH_FIXTURE_SIZE));
 ok&=report("Read-only same-permission check",NativeProtect(base,n,MapRead)==0);
 ok&=report("Writable promotion rejected",NativeProtect(base,n,MapRead|MapWrite)==-1);
 ok&=report("Executable promotion rejected",NativeProtect(base,n,MapRead|MapExecute)==-1);
 ok&=report("Writable alias rejected",NativeAcquireWritableView(base,n)==nullptr);
 if(n>P)ok&=report("Partial unmap rejected",NativeUnmap(base,P)==-1);
 if(WAYLITH_FIXTURE_SIZE>P){
  size_t tail=0;size_t length=WAYLITH_FIXTURE_SIZE-P;
  void* second=NativeMapReadOnlyAssembly(fixturePath,P,length,&tail);
  bool mapped=second!=MapFailed;
  ok&=report("Exact offset snapshot",mapped);
  if(mapped){ok&=report("Offset bytes and padding",memcmp(second,b+P,length)==0&&allZero(static_cast<unsigned char*>(second)+length,tail-length));
   ok&=report("Offset whole unmap",NativeUnmap(second,tail)==0);}
 }
 ok&=report("Assembly unchanged after rejected operations",hashBytes(b,WAYLITH_FIXTURE_SIZE)==WAYLITH_FIXTURE_FNV);
 ok&=report("Assembly whole unmap",NativeUnmap(base,n)==0);
 return ok?0:1;
}
