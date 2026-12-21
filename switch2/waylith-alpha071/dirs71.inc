
// SPDX-License-Identifier: GPL-3.0-or-later
#include <dirent.h>
#include <sys/stat.h>
#include <strings.h>
static std::atomic<void*> data71[8]{};
static std::atomic<unsigned> logs71{0};
extern "C" void Rd71Open(void* d,const char* path,int error){
    if(!path)return;
    size_t n=strlen(path);
    while(n && path[n-1]=='/')--n;
    bool data=n>=4 && (n==4 || path[n-5]=='/') && !strncasecmp(path+n-4,"Data",4);
    if(!data && !strstr(path,"/Mods") && !strstr(path,"/Data/") && !strstr(path,"/About"))return;
    if(data && d && n==strlen("/switch/waylith-alpha030-game/Data") && !strncmp(path,"/switch/waylith-alpha030-game/Data",n))for(auto& slot:data71){
        void* empty=nullptr;
        if(slot.compare_exchange_strong(empty,d))break;
    }
    if(logs71.fetch_add(1)<80){
        char line[320];
        snprintf(line,sizeof line,"Alpha071 managed OpenDir %p error=%d %.230s",d,error,path);
        WaylithStartupTrace(line);
    }
}
extern "C" void Rd71Close(void* d){
    for(auto& slot:data71){void* current=d;if(slot.compare_exchange_strong(current,nullptr))break;}
}
extern "C" int Rd71Entry(void* d,const char* name,int type){
    for(auto& slot:data71)if(slot.load()==d){
        int resolved=type;
        if(!strcmp(name,"Core")){
            struct stat st{};
            if(!stat("/switch/waylith-alpha030-game/Data/Core",&st) && S_ISDIR(st.st_mode))
                resolved=4;
        }
        if(logs71.fetch_add(1)<80){
            char line[200];
            snprintf(line,sizeof line,"Alpha071 Data %p entry=%.100s type=%d resolved=%d",d,name,type,resolved);
            WaylithStartupTrace(line);
        }
        return resolved;
    }
    return type;
}
extern "C" void Rd71Profiler(){
    WaylithStartupTrace("Alpha071 optional ProfilerBootStart disabled (MethodBodyUpdater unavailable)");
}
