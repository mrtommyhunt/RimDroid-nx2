// SPDX-License-Identifier: GPL-3.0-or-later
#include "signal44.h"
extern "C" bool Rd44Signal(unsigned stage);
struct Rd44SignalScope {
    CORINFO_METHOD_INFO* info;
    BYTE* original;
    BYTE body[sizeof rd44::replacement];
    Rd44SignalScope(CORINFO_METHOD_INFO* mi,MethodDesc* md):info(mi),original(mi->ILCode){
        if(!md || md->IsDynamicMethod())return;
        auto token=md->GetMemberDef();
        if(token!=0x060020c9 && token!=0x06007b02)return;
        auto* mod=md->GetModule();
        auto* pe=mod->GetPEAssembly();
        if(!pe)return;
        PCCOR_SIGNATURE sig=nullptr;
        DWORD len=0;
        md->GetSig(&sig,&len);
        if(!mod->IsSystem()){
            if(rd44::helper(pe->GetSimpleName(),md->GetName(),token,sig,len))Rd44Signal(1);
            return;
        }
        if(token!=0x06007b02 || !Rd44Signal(0))return;
        LPCUTF8 ns=nullptr;
        LPCUTF8 type=md->GetMethodTable()->GetFullyQualifiedNameInfo(&ns);
        if(!type || !ns || strcmp(type,"PosixSignalRegistration") || strcmp(ns,"System.Runtime.InteropServices") ||
           !rd44::registration(true,md->GetName(),token,sig,len,original,mi->ILCodeSize,mi->EHcount)){
            Rd44Signal(3);return;
        }
        memcpy(body,rd44::replacement,sizeof body);
        info->ILCode=body;
        Rd44Signal(2);
    }
    ~Rd44SignalScope(){if(info->ILCode==body)info->ILCode=original;}
};
