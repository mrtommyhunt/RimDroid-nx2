// SPDX-License-Identifier: GPL-3.0-or-later
// The local catalog detects corruption. It is not a signature or a trust boundary.
#include <strings.h>
struct Rd22File {char hash[65],name[132];unsigned bytes,rows;};
static Rd22File rd22Files[512];
static unsigned rd22Count;
static bool rd22Parse(FILE* f){
    unsigned count=0;bool game=false;
    char line[256];
    while(fgets(line,sizeof line,f)){
        if(count>=512)return false;
        auto& x=rd22Files[count];
        int used=0;
        if(sscanf(line,"%64[0-9a-f] %8u %8u %131[A-Za-z0-9_.+-]%n",x.hash,&x.bytes,&x.rows,x.name,&used)!=4 ||
           used<=0 || (strcmp(line+used,"\n") && strcmp(line+used,"\r\n")) ||
           strlen(x.hash)!=64 || line[64]!=' ' || !x.bytes || x.bytes>67108864 || x.rows>0xffffff ||
           strlen(x.name)<=4 || strcmp(x.name+strlen(x.name)-4,".dll") || strstr(x.name,"..") ||
           !strcasecmp(x.name,"System.Private.CoreLib.dll"))return false;
        for(unsigned j=0;j<count;j++)
            if(!strcasecmp(x.name,rd22Files[j].name)||!strcmp(x.hash,rd22Files[j].hash))return false;
        if(!strcmp(x.name,"RimWorld.dll"))game=x.bytes==298496 && x.rows>=74;
        count++;
    }
    if(ferror(f)||!game)return false;
    rd22Count=count;return true;
}
#ifndef RD22_TEST
extern "C" bool Rd22Open(FILE* out){
    if(rd22Count)return false;
    FILE* f=fopen("sdmc:/switch/waylith-alpha022-game/assemblies.sha256","rb");
    if(!f)return false;
    bool ok=rd22Parse(f);fclose(f);
    fprintf(out,"Local assembly index accepted=%d count=%u\n",int(ok),rd22Count);
    return ok;
}
static bool rd22Size(size_t n){
    for(unsigned i=0;i<rd22Count;i++)if(rd22Files[i].bytes==n)return true;
    return false;
}
static int rd22Match(const void* data,size_t n){
    if(!data||!rd22Size(n))return -1;
    unsigned char d[32];sha256CalculateHash(d,data,n);
    char h[65];for(unsigned i=0;i<32;i++)snprintf(h+i*2,3,"%02x",unsigned(d[i]));
    for(unsigned i=0;i<rd22Count;i++)if(rd22Files[i].bytes==n&&!strcmp(h,rd22Files[i].hash))return int(i);
    return -1;
}
extern "C" bool Rd22Authorize(const void* data,size_t n,unsigned token,bool entry){
    if((token>>24)!=6 || !(token&0xffffff) || !data || !rd22Size(n) || !query(data,n,Perm_R))return false;
    int id=rd22Match(data,n);
    return id>=0 && (token&0xffffff)<=rd22Files[id].rows &&
        entry==(!strcmp(rd22Files[id].name,"RimWorld.dll"));
}
#endif
