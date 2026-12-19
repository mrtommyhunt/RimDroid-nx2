// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdlib>
namespace rd21 {
struct Image {
    const unsigned char* b;
    size_t n;
    bool ok=true;
    Image(const unsigned char* data,size_t len):b(data),n(len){}
    bool fits(size_t p,size_t len){return p<=n && len<=n-p;}
    unsigned read(size_t p,unsigned len=4){
        if(!fits(p,len)||len>4){ok=false;return 0;}
        unsigned v=0;memcpy(&v,b+p,len);return v;
    }
    size_t raw(size_t sections,unsigned count,unsigned rva,unsigned len){
        for(unsigned i=0;i<count;i++){
            size_t row=sections+40*i;
            unsigned va=read(row+12),size=read(row+16);
            if(rva>=va && rva-va<size && len<=size-(rva-va)){
                size_t p=(size_t)read(row+20)+(rva-va);
                if(fits(p,len))return p;
            }
        }
        ok=false;return 0;
    }
    const char* name(size_t p,size_t end){
        if(p>=end||end>n){ok=false;return "";}
        for(size_t i=p;i<end && i-p<160;i++){
            unsigned c=b[i];
            if(!c)return (const char*)(b+p);
            if(c<32||c>126||c=='/'||c==92||c==':')break;
        }
        ok=false;return "";
    }
    bool inspect(FILE* out,const char* root,bool game){
        if(n>1024*1024 || read(0,2)!=0x5a4d)return false;
        size_t pe=read(60),opt=pe+24;
        unsigned cnt=read(pe+6,2),os=read(pe+20,2),magic=read(opt,2);
        if(read(pe)!=0x4550||!cnt||cnt>64||(magic!=267&&magic!=523))return false;
        size_t cli=raw(opt+os,cnt,read(opt+(magic==267?96:112)+112),72);
        unsigned token=read(cli+20),ms=read(cli+12);
        size_t meta=raw(opt+os,cnt,read(cli+8),ms);
        if(!ok||!(read(cli+16)&1)||read(meta)!=0x424a5342||ms<24||(token>>24)!=6)return false;
        size_t p=meta+16+((size_t(read(meta+12))+3)&~size_t(3)),end=meta+ms;
        unsigned streams=read(p+2,2);p+=4;
        size_t st=0,se=0,t=0,te=0;
        if(streams>16)return false;
        for(unsigned i=0;i<streams;i++){
            size_t base=meta+read(p),len=read(p+4);
            const char* key=name(p+8,end);
            if(!ok||base>end||len>end-base)return false;
            if(!strcmp(key,"#Strings")){st=base;se=base+len;}
            if(!strcmp(key,"#~")){t=base;te=base+len;}
            p+=8+((strlen(key)+4)&~size_t(3));
        }
        if(!t||!st||t+24>te)return false;
        unsigned h=read(t+6,1),s=(h&1)?4:2,g=(h&2)?4:2,z=(h&4)?4:2;
        unsigned rows[64]={};p=t+24;
        for(unsigned i=0;i<64;i++)if(read(t+8+i/8,1)&(1u<<(i%8))){
            rows[i]=read(p);p+=4;
            if(rows[i]>=65536)return false;
        }
        auto coded=[&](uint64_t mask,unsigned bits)->unsigned{
            for(unsigned i=0;i<64;i++)if((mask>>i&1)&&rows[i]>=(65536u>>bits))return 4;
            return 2;
        };
        auto bit=[](unsigned i){return 1ULL<<i;};
        unsigned td=coded(bit(2)|bit(1)|bit(27),2);
        unsigned width[]={2+s+3*g,coded(bit(0)|bit(26)|bit(35)|bit(1),2)+2*s,
            8+2*s+td,2,2+s+z,2,10+s+z,2,6,2+td,
            coded(bit(2)|bit(1)|bit(26)|bit(6)|bit(27),3)+s+z,
            2+coded(bit(4)|bit(8)|bit(23),2)+z,
            coded(0x1dc90c924757ULL,5)+coded(bit(6)|bit(10),3)+z,
            coded(bit(4)|bit(8),1)+z,2+coded(bit(2)|bit(6)|bit(32),2)+z,
            8,6,z,4,2,2+s+td,4,2,2+s+z,4+coded(bit(20)|bit(23),1),
            2+2*coded(bit(6)|bit(10),1),s,z,4+coded(bit(4)|bit(6),1)+s,
            6,8,4,16+z+2*s,4,12,12+2*z+2*s};
        if(h&64)p+=4;
        size_t start[36];
        for(unsigned i=0;i<36;i++){
            start[i]=p;p+=size_t(rows[i])*width[i];if(p>te)return false;
        }
        unsigned rid=token&0xffffff;
        if(!ok||!rid||rid>rows[6]||rows[32]!=1||rows[35]>512)return false;
        const char* method=name(st+read(start[6]+(rid-1)*width[6]+8,s),se);
        const char* type="",*ns="";
        for(unsigned i=0;i<rows[2];i++){
            size_t row=start[2]+i*width[2];
            if(read(row+width[2]-2,2)>rid)break;
            type=name(st+read(row+4,s),se);ns=name(st+read(row+4+s,s),se);
        }
        size_t a=start[32];
        unsigned major=read(a+4,2),minor=read(a+6,2),build=read(a+8,2),rev=read(a+10,2);
        const char* assembly=name(st+read(a+16+z,s),se);
        if(!ok)return false;
        fprintf(out,"CLI %s %u.%u.%u.%u entry 0x%08x %s.%s.%s refs=%u\n",assembly,major,minor,build,rev,token,ns,type,method,rows[35]);
        if(game && (major!=1||minor!=7||build!=5028||rev!=893||token!=0x0600004a||
            strcmp(assembly,"RimWorld")||strcmp(ns,"RimWorldWaylith")||strcmp(type,"Program")||strcmp(method,"Main")))return false;
        unsigned missing=0;
        for(unsigned i=0;i<rows[35];i++){
            const char* ref=name(st+read(start[35]+i*width[35]+12+z,s),se);
            if(!ok||!*ref)return false;
            char path[512];int len=snprintf(path,sizeof path,"%s/%s.dll",root,ref);
            if(len<0||size_t(len)>=sizeof path)return false;
            FILE* f=fopen(path,"rb");
            fprintf(out,"Direct reference %s.dll %s\n",ref,f?"present":"absent at game root");
            if(f)fclose(f);else ++missing;
        }
        fprintf(out,"Direct references absent at root=%u (presence only)\n",missing);
        return ok;
    }
};
static bool scan(FILE* out,const char* root){
    char path[512];snprintf(path,sizeof path,"%s/RimWorld.dll",root);
    FILE* f=fopen(path,"rb");if(!f)return false;
    auto* b=(unsigned char*)malloc(298496);
    bool good=b && fread(b,1,298496,f)==298496 && fgetc(f)==EOF && !ferror(f);
    fclose(f);
    if(good){Image image{b,298496};good=image.inspect(out,root,true);}
    free(b);return good;
}
}
