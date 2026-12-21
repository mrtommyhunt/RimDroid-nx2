
#include <errno.h>
static void checkExpansion90(void){
    const char* paths[]={
      "sdmc:/switch/waylith-alpha030-game/Data/Core/Defs/Misc/ExpansionDefs/ExpansionDefs.xml",
      "/switch/waylith-alpha030-game/Data/Core/Defs/Misc/ExpansionDefs/ExpansionDefs.xml"};
    int saved=errno;
    for(int i=0;i<2;++i){
        char msg[192];
        errno=0;
        FILE* f=fopen(paths[i],"rb");
        if(!f){
            int err=errno;
            snprintf(msg,sizeof msg,"Alpha090 ExpansionDefs.xml path=%s open failed errno=%d",i?"absolute":"sdmc",err);
        }else{
            unsigned char data[512];
            size_t n=0,k;
            while(n<4194304 && (k=fread(data,1,sizeof data,f))>0)n+=k;
            snprintf(msg,sizeof msg,"Alpha090 ExpansionDefs.xml path=%s bytes=%zu eof=%d error=%d",i?"absolute":"sdmc",n,!!feof(f),!!ferror(f));
            fclose(f);
        }
        WaylithStartupTrace(msg);
    }
    errno=saved;
}
