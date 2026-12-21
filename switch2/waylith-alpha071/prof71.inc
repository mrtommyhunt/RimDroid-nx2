// SPDX-License-Identifier: GPL-3.0-or-later
extern "C" void Rd71Profiler();
struct Rd71Scope {
    CORINFO_METHOD_INFO* mi;
    BYTE* original;
    unsigned size;
    BYTE ret[1];
    Rd71Scope(CORINFO_METHOD_INFO* info,MethodDesc* md):mi(info),original(info->ILCode),size(info->ILCodeSize),ret{0x2a}{
        if(!original || !size || !md || md->IsDynamicMethod() || md->IsNoMetadata() ||
           md->GetMemberDef()!=0x06003de6 || strcmp(md->GetName(),".cctor"))return;
        auto* pe=md->GetModule()->GetPEAssembly();
        const char* image=pe ? pe->GetSimpleName() : nullptr;
        LPCUTF8 ns=nullptr;
        const char* owner=md->GetMethodTable()->GetFullyQualifiedNameInfo(&ns);
        PCCOR_SIGNATURE sig=nullptr;
        DWORD len=0;
        md->GetSig(&sig,&len);
        if(!image || strcmp(image,"Assembly-CSharp") || !owner || strcmp(owner,"ProfilerBootStart") ||
           !ns || strcmp(ns,"Verse.ProfilerUI") || !sig || len!=3 || sig[0] || sig[1] || sig[2]!=1 || info->EHcount)return;
        Rd71Profiler();
        mi->ILCode=ret;mi->ILCodeSize=1;
    }
    ~Rd71Scope(){if(mi->ILCode==ret){mi->ILCode=original;mi->ILCodeSize=size;}}
};
