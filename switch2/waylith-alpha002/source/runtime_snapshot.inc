// SPDX-License-Identifier: GPL-3.0-or-later
// Exact source-built v009 runtime assemblies, immutable data only.
extern "C" int WaylithRuntimeSnapshot(FILE* out){
 if(!out)return 1;
 const char* paths[]={"sdmc:/switch/waylith-alpha002-runtime/System.Private.CoreLib.dll","sdmc:/switch/waylith-alpha002-runtime/Probe.dll"};
 const size_t sizes[]={5167104,4608};
 bool ok=true;
 for(unsigned i=0;i<2;i++){
  auto report=[out,&ok](const char* what,bool yes){fprintf(out,"%s: %s\n",what,yes?"PASS":"FAIL");fflush(out);ok&=yes;return yes;};
  fprintf(out,"Exact source-built runtime file: %s (%zu bytes expected)\n",paths[i],sizes[i]);fflush(out);
  int fd=open(paths[i],O_RDONLY);
  if(!report("Runtime descriptor open",fd>=0))continue;
  void* view=NativeMap(nullptr,sizes[i],MapRead,MapShared,fd,0);
  bool mapped=report("Actual PAL read-only runtime snapshot",view!=MapFailed);
  report("Runtime descriptor close",close(fd)==0);
  if(!mapped)continue;
  size_t n=(sizes[i]+P-1)&~(P-1);
  report("CoreCLR runtime SHA256 and RO mapping after close",query(view,n,Perm_R)&&alphaKnownRuntime(view,sizes[i]));
  report("Runtime zero padding",allZero(static_cast<unsigned char*>(view)+sizes[i],n-sizes[i]));
  report("Runtime write promotion rejected",NativeProtect(view,n,MapRead|MapWrite)==-1);
  report("Runtime RX promotion rejected",NativeProtect(view,n,MapRead|MapExecute)==-1);
  report("Runtime writable alias rejected",NativeAcquireWritableView(view,n)==nullptr);
  report("Runtime partial unmap rejected",NativeUnmap(view,P)==-1);
  report("Runtime entire mapping released",NativeUnmap(view,sizes[i])==0);
 }
 fprintf(out,"Exact source-built CoreCLR files mapped: %s (data only, NOT assembly load)\n",ok?"PASS":"FAIL");fflush(out);
 return ok?0:1;
}
