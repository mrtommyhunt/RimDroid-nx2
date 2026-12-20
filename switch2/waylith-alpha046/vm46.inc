// SPDX-License-Identifier: GPL-3.0-or-later
#include "signal44.h"
#include "caller46.h"
extern "C" bool Rd45Alternate();
extern "C" void Rd46Event(unsigned,unsigned,unsigned);
struct Rd46Scope {
    CORINFO_METHOD_INFO* info;
    BYTE* original;
    unsigned size;
    BYTE* copy;
    BYTE absent[2];
    Rd46Scope(CORINFO_METHOD_INFO* mi,MethodDesc* md):
        info(mi),original(mi->ILCode),size(mi->ILCodeSize),copy(nullptr),absent{0x14,0x2a}{
        if(!md || md->IsDynamicMethod() || !original || !size)return;
        auto token=md->GetMemberDef();
        if(token!=0x060020be && token!=0x060020c9)return;
        auto* mod=md->GetModule();
        auto* pe=mod->GetPEAssembly();
        if(!pe || !pe->GetSimpleName() || strcmp(pe->GetSimpleName(),"Waylith"))return;
        auto* meta=mod->GetMDImport();
        LPCSTR name=nullptr;
        PCCOR_SIGNATURE sig=nullptr;
        ULONG len=0;
        const mdMethodDef helper=0x060020c9;
        if(!meta->IsValidToken(helper) || FAILED(meta->GetNameOfMethodDef(helper,&name)) ||
            FAILED(meta->GetSigOfMethodDef(helper,&len,&sig)) ||
            !rd44::helper(pe->GetSimpleName(),name,helper,sig,len)){Rd46Event(0,0,0);return;}
        if(token==helper){
            if(!Rd45Alternate() || mi->EHcount || mi->maxStack<1){Rd46Event(3,0,0);return;}
            info->ILCode=absent;
            info->ILCodeSize=2;
            Rd46Event(2,0,0);
            return;
        }
        if(strcmp(md->GetName(),".ctor") || size>8192)return;
        rd46::Plan plan;
        copy=new BYTE[size];
        memcpy(copy,original,size);
        bool matched=plan.apply(copy,size);
        if(matched && !Rd45Alternate())info->ILCode=copy;
        Rd46Event(Rd45Alternate()?4:matched?1:0,plan.count,plan.unexpected);
    }
    ~Rd46Scope(){
        if(copy || info->ILCode==absent){info->ILCode=original;info->ILCodeSize=size;}
        delete[] copy;
    }
};
