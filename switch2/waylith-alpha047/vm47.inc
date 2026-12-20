// SPDX-License-Identifier: GPL-3.0-or-later
#include "console47.h"
extern "C" void Rd47Event(unsigned);
struct Rd47Scope {
    CORINFO_METHOD_INFO* info;
    BYTE* original;
    BYTE body[sizeof rd47::add];
    Rd47Scope(CORINFO_METHOD_INFO* mi,MethodDesc* md):info(mi),original(mi->ILCode){
        if(!md || md->IsDynamicMethod())return;
        auto token=md->GetMemberDef();
        if(token!=0x06000050 && token!=0x06000051 && token!=0x06007b02 && token!=0x06007afd)return;
        auto* mod=md->GetModule();
        if(mod->IsSystem()){
            if(token==0x06007b02 || token==0x06007afd)Rd47Event(3);
            return;
        }
        auto* pe=mod->GetPEAssembly();
        if(!pe || !pe->GetSimpleName() || strcmp(pe->GetSimpleName(),"System.Console"))return;
        LPCUTF8 ns=nullptr;
        LPCUTF8 type=md->GetMethodTable()->GetFullyQualifiedNameInfo(&ns);
        if(!ns || !type || strcmp(ns,"System") || strcmp(type,"Console"))return;
        PCCOR_SIGNATURE sig=nullptr;
        DWORD len=0;
        md->GetSig(&sig,&len);
        unsigned stage=rd47::check(token,md->GetName(),sig,len,original,mi->ILCodeSize);
        if(stage==1){
            rd47::prepare(body);
            mi->ILCode=body;
        }
        Rd47Event(stage);
    }
    ~Rd47Scope(){if(info->ILCode==body)info->ILCode=original;}
};
