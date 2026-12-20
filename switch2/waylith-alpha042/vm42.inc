// SPDX-License-Identifier: GPL-3.0-or-later
#include "platform42.h"
extern "C" void Rd42Stage(unsigned);
struct Rd42PlatformScope {
    CORINFO_METHOD_INFO* info;
    BYTE* original;
    BYTE* copy;
    Rd42PlatformScope(CORINFO_METHOD_INFO* mi,MethodDesc* md):info(mi),original(mi->ILCode),copy(nullptr){
        if(!md || md->IsDynamicMethod() || md->GetMemberDef()!=0x06000010 || strcmp(md->GetName(),".cctor"))return;
        auto* mod=md->GetModule();
        auto* pe=mod->GetPEAssembly();
        if(!pe || !pe->GetSimpleName() || strcmp(pe->GetSimpleName(),"Brutal.Core.Common"))return;
        LPCUTF8 ns=nullptr;
        LPCUTF8 cls=md->GetMethodTable()->GetFullyQualifiedNameInfo(&ns);
        if(!cls || !ns || strcmp(cls,"Platform") || strcmp(ns,"Brutal") || !original ||
           !mi->ILCodeSize || mi->ILCodeSize>4096 || mi->EHcount){Rd42Stage(0);return;}
        auto* meta=mod->GetMDImport();
        copy=new BYTE[mi->ILCodeSize];
        memcpy(copy,original,mi->ILCodeSize);
        bool ok=rd42::selectLinux(copy,mi->ILCodeSize,[meta](uint32_t token)->int{
            mdToken parent=0;
            LPCSTR name=nullptr,space=nullptr,type=nullptr;
            PCCOR_SIGNATURE sig=nullptr;
            ULONG len=0;
            if(TypeFromToken(token)!=mdtMemberRef || !meta->IsValidToken(token) ||
               FAILED(meta->GetParentOfMemberRef(token,&parent)) || TypeFromToken(parent)!=mdtTypeRef ||
               FAILED(meta->GetNameOfTypeRef(parent,&space,&type)) || !space || !type ||
               strcmp(space,"System") || strcmp(type,"OperatingSystem") ||
               FAILED(meta->GetNameAndSigOfMemberRef(token,&sig,&len,&name)) || !name ||
               !sig || len!=3 || sig[0]!=0 || sig[1]!=0 || sig[2]!=ELEMENT_TYPE_BOOLEAN)return 0;
            return !strcmp(name,"IsWindows")?1:!strcmp(name,"IsLinux")?2:!strcmp(name,"IsMacOS")?3:0;
        });
        if(ok)info->ILCode=copy;
        Rd42Stage(ok?1:0);
    }
    ~Rd42PlatformScope(){if(copy){info->ILCode=original;delete[] copy;}}
};
