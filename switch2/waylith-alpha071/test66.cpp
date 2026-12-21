// SPDX-License-Identifier: GPL-3.0-or-later
#include <cassert>
#include <stdint.h>
using BYTE=uint8_t;
using DWORD=unsigned;
using LPCUTF8=const char*;
using PCCOR_SIGNATURE=const BYTE*;
struct CORINFO_METHOD_INFO{BYTE* ILCode;unsigned ILCodeSize,EHcount;};
static bool silent=true,compare=false;
static unsigned selected;
struct MethodDesc {
 unsigned token=0x0600003f;
 const char* image="RimWorld"; const char* type="Bootstrap";
 const char* name="RegisterAudioMixerGroup";
 BYTE sig[10]={0,3,1,18,0x81,5,14,12}; unsigned len=8;
 bool IsDynamicMethod(){return false;}
 bool IsNoMetadata(){return false;}
 unsigned GetMemberDef(){return token;}
 MethodDesc* GetModule(){return this;}
 MethodDesc* GetPEAssembly(){return this;}
 MethodDesc* GetMethodTable(){return this;}
 const char* GetSimpleName(){return image;}
 const char* GetName(){return name;}
 const char* GetFullyQualifiedNameInfo(LPCUTF8*){return type;}
 void GetSig(PCCOR_SIGNATURE* p,DWORD* n){*p=sig;*n=len;}
};
#include "vm66.inc"
extern "C" bool Rd66Silent(){return silent;}
extern "C" bool Rd66Compare(){return compare;}
extern "C" void Rd66Event(unsigned u,const BYTE*,unsigned,unsigned,unsigned){selected=u;}
void run(MethodDesc d,bool expect,unsigned eh=0){
 BYTE code[8]={1}; CORINFO_METHOD_INFO mi{code,8,eh};
 selected=0;
 { Rd66Scope guard(&mi,&d);
   assert(selected==unsigned(expect));
   if(expect)assert(mi.ILCode!=code && mi.ILCodeSize==1 && *mi.ILCode==0x2a);
   else assert(mi.ILCode==code && mi.ILCodeSize==8);
 }
 assert(mi.ILCode==code && mi.ILCodeSize==8 && mi.EHcount==eh && code[0]==1);
}
int main(){
 MethodDesc d;run(d,true);run(d,false,1);
 silent=false;run(d,false);silent=true;compare=true;run(d,false);compare=false;
 d.type="Other";run(d,false);d={};d.name="Other";run(d,false);
 d={};d.image="Other";run(d,false);d={};d.token++;run(d,false);
 d={};d.sig[2]=2;run(d,false);d={};d.sig[3]=16;run(d,false);
 d={};d.sig[4]=0xff;run(d,false);
 d={};for(unsigned i=0;i<8;i++){d.len=i;run(d,false);}
 d={};d.len++;run(d,false);
}

