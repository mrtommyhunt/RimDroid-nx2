#include "policy52.h"
extern "C" bool Rd52Missing();
extern "C" void Rd52Method(unsigned,const char*,const char*,const char*,unsigned,unsigned);
struct Rd52Scope {
    CORINFO_METHOD_INFO* mi;
    BYTE* saved;
    unsigned size,eh;
    BYTE copy[19];
    Rd52Scope(CORINFO_METHOD_INFO* info,MethodDesc* md):mi(info),saved(info->ILCode),size(info->ILCodeSize),eh(info->EHcount){
        if(!md || md->IsDynamicMethod() || !saved || !size)return;
        auto* mod=md->GetModule();
        auto* pe=mod->GetPEAssembly();
        if(!pe || !pe->GetSimpleName() || strcmp(pe->GetSimpleName(),"Waylith"))return;
        unsigned token=md->GetMemberDef();
        bool watch=token==0x06002230 || token==0x0600225c || token==0x060012b6 ||
            token==0x0600050d || token==0x060003f1 || token==0x06000f28;
        if(!watch && (size!=19 || eh || saved[0]!=0x28))return;
        LPCUTF8 ns=nullptr;
        LPCUTF8 name=md->GetMethodTable()->GetFullyQualifiedNameInfo(&ns);
        PCCOR_SIGNATURE sig=nullptr;
        DWORD len=0;
        md->GetSig(&sig,&len);
        unsigned action=0;
        if(rd52::profiler(Rd52Missing(),token,ns,name,md->GetName(),sig,len)){
            copy[0]=0x2a;mi->ILCode=copy;mi->ILCodeSize=1;mi->EHcount=0;action=1;
        }else if(size==19 && !eh){
            memcpy(copy,saved,size);
            auto* meta=mod->GetMDImport();
            if(rd52::portable(copy,size,[meta](uint32_t t)->int{
                mdToken parent=0;
                LPCSTR space=nullptr,type=nullptr,method=nullptr;
                PCCOR_SIGNATURE s=nullptr;
                ULONG n=0;
                if(TypeFromToken(t)!=mdtMemberRef || !meta->IsValidToken(t) ||
                   FAILED(meta->GetParentOfMemberRef(t,&parent)) || TypeFromToken(parent)!=mdtTypeRef ||
                   FAILED(meta->GetNameOfTypeRef(parent,&space,&type)) || !type ||
                   FAILED(meta->GetNameAndSigOfMemberRef(t,&s,&n,&method)) || !method ||
                   !s || n!=3 || s[0] || s[1])return 0;
                if(!strcmp(type,"Arm64")){
                    if(!strcmp(method,"get_IsSupported") && s[2]==2)return 1;
                    if(!strcmp(method,"ReadVirtualCounter") && s[2]==11)return 2;
                }
                return space && !strcmp(space,"System.Diagnostics") && !strcmp(type,"Stopwatch") &&
                       !strcmp(method,"GetTimestamp") && s[2]==10 ? 3 : 0;
            })){
                mi->ILCode=copy;mi->ILCodeSize=6;action=2;
            }
        }
        if(watch || action)Rd52Method(token,ns,name,md->GetName(),size,action);
    }
    ~Rd52Scope(){if(mi->ILCode==copy){mi->ILCode=saved;mi->ILCodeSize=size;mi->EHcount=eh;}}
};
