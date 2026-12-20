// SPDX-License-Identifier: GPL-3.0-or-later
#include "audio48.h"
extern "C" void Rd48Audio(unsigned,const uint8_t*,unsigned);
struct Rd48Scope {
    CORINFO_METHOD_INFO* info;
    BYTE* original;
    unsigned size,clauses;
    BYTE empty[1];
    Rd48Scope(CORINFO_METHOD_INFO* mi,MethodDesc* md):info(mi),original(mi->ILCode),
        size(mi->ILCodeSize),clauses(mi->EHcount),empty{0x2a}{
        if(!md || md->IsDynamicMethod() || md->GetMemberDef()!=0x06000149)return;
        auto* pe=md->GetModule()->GetPEAssembly();
        if(!pe || !pe->GetSimpleName() || strcmp(pe->GetSimpleName(),"Waylith"))return;
        PCCOR_SIGNATURE sig=nullptr;
        DWORD len=0;
        md->GetSig(&sig,&len);
        bool silent=original && size && rd48::matches(pe->GetSimpleName(),md->GetName(),md->GetMemberDef(),sig,len);
        if(silent){mi->ILCode=empty;mi->ILCodeSize=1;mi->EHcount=0;}
        Rd48Audio(silent?1:0,sig,len);
    }
    ~Rd48Scope(){
        if(info->ILCode==empty){info->ILCode=original;info->ILCodeSize=size;info->EHcount=clauses;}
    }
};
