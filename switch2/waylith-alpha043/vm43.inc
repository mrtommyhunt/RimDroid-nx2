// SPDX-License-Identifier: GPL-3.0-or-later
#include "signal43.h"
extern "C" void Rd43Signal(unsigned,const uint8_t*,unsigned,unsigned);
struct Rd43SignalScope {
    CORINFO_METHOD_INFO* info;
    BYTE* original;
    unsigned size;
    unsigned clauses;
    BYTE body[1];
    Rd43SignalScope(CORINFO_METHOD_INFO* mi,MethodDesc* md):
        info(mi),original(mi->ILCode),size(mi->ILCodeSize),clauses(mi->EHcount),body{0x2a}{
        if(!md || md->IsDynamicMethod() || md->GetMemberDef()!=0x060020c9)return;
        auto* pe=md->GetModule()->GetPEAssembly();
        if(!pe || !pe->GetSimpleName() || strcmp(pe->GetSimpleName(),"Waylith"))return;
        PCCOR_SIGNATURE sig=nullptr;
        DWORD len=0;
        md->GetSig(&sig,&len);
        bool match=original && size && rd43::matches(pe->GetSimpleName(),md->GetName(),md->GetMemberDef(),sig,len);
        if(match){
            mi->ILCode=body;
            mi->ILCodeSize=1;
            mi->EHcount=0;
        }
        Rd43Signal(match?1:0,sig,len,clauses);
    }
    ~Rd43SignalScope(){
        if(info->ILCode==body){
            info->ILCode=original;
            info->ILCodeSize=size;
            info->EHcount=clauses;
        }
    }
};
