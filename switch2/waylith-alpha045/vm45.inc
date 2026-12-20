// SPDX-License-Identifier: GPL-3.0-or-later
#include "signal44.h"
#include "signal45.h"
extern "C" bool Rd45Alternate();
extern "C" bool Rd44Signal(unsigned stage);
struct Rd44SignalScope {
    CORINFO_METHOD_INFO* info;
    BYTE* original;
    unsigned savedSize;
    BYTE body[sizeof rd45::tokenBody];
    Rd44SignalScope(CORINFO_METHOD_INFO* mi,MethodDesc* md):info(mi),original(mi->ILCode),savedSize(mi->ILCodeSize){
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
        if(mi->maxStack<2){Rd44Signal(3);return;}
        bool alternate=Rd45Alternate();
        mi->ILCodeSize=alternate?sizeof rd45::defaultBody:sizeof rd45::tokenBody;
        memcpy(body,alternate?rd45::defaultBody:rd45::tokenBody,mi->ILCodeSize);
        info->ILCode=body;
        Rd44Signal(2);
    }
    ~Rd44SignalScope(){if(info->ILCode==body){info->ILCode=original;info->ILCodeSize=savedSize;}}
};
