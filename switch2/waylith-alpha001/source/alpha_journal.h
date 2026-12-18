// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdio>
#include <cstring>
#include <ctime>
#include <cerrno>
#include <unistd.h>
#include <sys/stat.h>
static constexpr const char* alphaLog="sdmc:/rimdroid-nx2-waylith.log";
static constexpr const char* gameRoot="sdmc:/switch/waylith-game";
static bool alphaSync(FILE* f){return fflush(f)==0 && fsync(fileno(f))==0;}
static bool alphaStage(FILE* f,const char* stage){
    return fprintf(f,"ALPHA STAGE: %s\n",stage)>0 && alphaSync(f);
}
// A bounded tail scan. Not a forensic dump or proof of crash cause.
static bool alphaPrevious(FILE* f,char* stage,size_t capacity){
    if(!capacity)return false;
    snprintf(stage,capacity,"unknown checkpoint");
    if(fseek(f,0,SEEK_END)!=0)return false;
    long size=ftell(f);if(size<0)return false;
    const long window=65536;long start=size>window?size-window:0;
    if(fseek(f,start,SEEK_SET)!=0)return false;
    char line[512];bool active=false;
    if(start) (void)fgets(line,sizeof line,f);
    while(fgets(line,sizeof line,f)){
        if(!strchr(line,'\n')) {int c;while((c=fgetc(f))!=EOF&&c!='\n'){} continue;}
        if(!strncmp(line,"ALPHA BEGIN:",12)){active=true;snprintf(stage,capacity,"begin");}
        else if(!strncmp(line,"ALPHA END:",10))active=false;
        else if(active&&!strncmp(line,"ALPHA STAGE: ",13)){
            line[strcspn(line,"\r\n")]=0;snprintf(stage,capacity,"%s",line+13);
        }
    }
    clearerr(f);return active;
}
static FILE* alphaOpen(const char* path,const char* mode){
    FILE* f=fopen(path,"a+");if(!f)return nullptr;
    char stage[160];bool interrupted=alphaPrevious(f,stage,sizeof stage);
    if(fseek(f,0,SEEK_END)!=0){fclose(f);return nullptr;}
    if(interrupted)fprintf(f,"\nALPHA RECOVERY: previous session ended without clean marker; last durable stage=%s; cause unknown (crash, reset or forced close).\n",stage);
    fprintf(f,"\n----- Boot: Waylith alpha001 timestamp=%lld -----\nALPHA BEGIN: %s\n",(long long)time(nullptr),mode);
    if(!alphaSync(f)){fclose(f);return nullptr;}return f;
}
static bool alphaEnd(FILE* f,const char* result){
    bool ok=fprintf(f,"ALPHA END: %s\nDiagnostics exit requested\n",result)>0&&alphaSync(f);
    return fclose(f)==0 && ok;
}
static bool alphaFile(FILE* out,const char* root,const char* name,int kind){
    char path[512];int n=snprintf(path,sizeof path,"%s/%s",root,name);
    if(n<0||n>=(int)sizeof path)return false;
    struct stat st{};bool ok=stat(path,&st)==0&&S_ISREG(st.st_mode)&&st.st_size>0;
    FILE* in=ok?fopen(path,"rb"):nullptr;ok=in!=nullptr;
    if(in){
        unsigned char b[64]{};
        if(kind==1){ // basic PE signature only, not CLI or IL validation
            ok=fread(b,1,64,in)==64&&b[0]=='M'&&b[1]=='Z';
            unsigned long off=(unsigned long)b[60]|((unsigned long)b[61]<<8)|((unsigned long)b[62]<<16)|((unsigned long)b[63]<<24);
            ok=ok&&off>=64&&off<=1048576&&off+4<=(unsigned long long)st.st_size&&fseek(in,(long)off,SEEK_SET)==0&&fread(b,1,4,in)==4&&!memcmp(b,"PE\0\0",4);
        }else if(kind==2) ok=fread(b,1,4,in)==4&&b[0]=='P'&&b[1]=='K'&&b[2]==3&&b[3]==4;
        else if(kind==3){
            char v[128]{};size_t got=fread(v,1,sizeof v-1,in);
            while(got&&(v[got-1]=='\r'||v[got-1]=='\n'||v[got-1]==' '))v[--got]=0;
            ok=st.st_size<(off_t)sizeof v&&!strcmp(v,"1.7.5028 rev893");
        }
        fclose(in);
    }
    fprintf(out,"Game input %s: %s (bytes=%lld)\n",name,ok?"PASS":"MISSING/INVALID",(long long)(ok?st.st_size:0));
    return alphaSync(out)&&ok;
}
static int alphaGamePreflight(FILE* f,const char* root){
    if(!alphaStage(f,"owned game input preflight (read-only)"))return 1;
    bool ok=true;
    ok=alphaFile(f,root,"Version.txt",3)&&ok;
    ok=alphaFile(f,root,"RimWorld.dll",1)&&ok;
    ok=alphaFile(f,root,"RimWorld.runtimeconfig.json",0)&&ok;
    ok=alphaFile(f,root,"RimWorld.deps.json",0)&&ok;
    ok=alphaFile(f,root,"Assets.zip",2)&&ok;
    fprintf(f,"Game input header/presence check: %s; no assembly loaded, no assets extracted.\n",ok?"PASS":"FAIL");
    if(!alphaStage(f,"runtime gate: GC suspension, dynamic JIT, managed loader and engine integration not verified"))return 1;
    fprintf(f,"GAME BOOT BLOCKED: no managed/game execution. No game files changed.\n");
    return alphaSync(f)&&ok?0:1;
}
