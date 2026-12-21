
#include "delegate69.h"
extern "C" bool Rd69Begin(const void* stub,const void* mod,const void* base,size_t size,unsigned token,const uint8_t* sig,unsigned len){
    if(!rd22Game || !rd12::mine() || !rd18.module || !stub || !mod)return false;
    Rd15Gate();
    const char* image=Rd33Image(base,size,token);
    bool ok=rd69::valid(image,token,sig,len);
    char line[256],hex[65]={};
    for(unsigned i=0;sig && i<len && i<32;i++)snprintf(hex+i*2,3,"%02x",unsigned(sig[i]));
    snprintf(line,sizeof line,"Alpha071 multicast candidate %.70s Invoke=%08x eligible=%d sig=%s",image?image:"?",token,int(ok),hex);
    WaylithStartupTrace(line);
    if(!ok)return false;
    rd12::Rd32Lock lock(&rd33Lock);
    Handle h=threadGetCurHandle();
    if(!h)return false;
    for(auto& x:rd33Scopes)if(x.thread==h)return false;
    for(auto& x:rd33Scopes)if(!x.thread){x={h,stub,mod,token};return true;}
    return false;
}

