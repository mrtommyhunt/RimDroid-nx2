#include "compression79.h"
#include <cassert>
int main(){
 const char* owner="System.IO.Compression.dll";
 const char* shared="com.rlabrecque.steamworks.net.dll";
 const char* lib="libSystem.IO.Compression.Native";
 unsigned token=0x06000001;
 for(auto& e:rd79::imports){
   assert(rd79::allow(owner,shared,true,token,lib,e.name,e.sig,e.length));
   assert(rd79::allow(owner,owner,false,token,lib,e.name,e.sig,e.length));
   assert(!rd79::allow(owner,shared,true,token+1,lib,e.name,e.sig,e.length));
   assert(!rd79::allow(owner,owner,true,token,lib,e.name,e.sig,e.length));
   assert(!rd79::allow(shared,shared,true,token,lib,e.name,e.sig,e.length));
   assert(!rd79::allow(owner,shared,true,token,"other",e.name,e.sig,e.length));
   assert(!rd79::allow(owner,shared,true,token,lib,"other",e.sig,e.length));
   assert(!rd79::allow(owner,shared,true,token,lib,e.name,e.sig,e.length-1));
   auto copy=e;copy.sig[e.length-1]^=1;
   assert(!rd79::allow(owner,shared,true,token,lib,e.name,copy.sig,e.length));
   token++;
 }
 assert(token==0x06000009);
}