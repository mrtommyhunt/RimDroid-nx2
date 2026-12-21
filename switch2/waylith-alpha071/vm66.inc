// SPDX-License-Identifier: GPL-3.0-or-later
#include "policy66.h"
extern "C" bool Rd66Silent();
extern "C" bool Rd66Compare();
extern "C" void Rd66Event(unsigned,const uint8_t*,unsigned,unsigned,unsigned);
struct Rd66Scope {
    CORINFO_METHOD_INFO* info;
    BYTE* saved;
    unsigned size;
    BYTE silentReturn[1];
    Rd66Scope(CORINFO_METHOD_INFO* mi,MethodDesc* md):info(mi),saved(mi->ILCode),
        size(mi->ILCodeSize),silentReturn{0x2a}{
        if(!saved || !md || md->IsDynamicMethod() || md->IsNoMetadata() ||
           md->GetMemberDef()!=0x0600003f)return;
        auto* pe=md->GetModule()->GetPEAssembly();
        const char* image=pe ? pe->GetSimpleName() : nullptr;
        if(!image || strcmp(image,"RimWorld"))return;
        LPCUTF8 ns=nullptr;
        const char* owner=md->GetMethodTable()->GetFullyQualifiedNameInfo(&ns);
        PCCOR_SIGNATURE sig=nullptr;
        DWORD len=0;
        md->GetSig(&sig,&len);
        bool use=rd66::eligible(Rd66Silent(),Rd66Compare(),image,owner,md->GetName(),
                               md->GetMemberDef(),sig,len,size,mi->EHcount);
        Rd66Event(use?1u:0u,sig,len,size,mi->EHcount);
        if(use){info->ILCode=silentReturn;info->ILCodeSize=1;}
    }
    ~Rd66Scope(){
        if(info->ILCode==silentReturn){info->ILCode=saved;info->ILCodeSize=size;}
    }
};

