// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <dirent.h>
#include <cstring>
#include <strings.h>
#include <sys/stat.h>
#include <cstdio>
static bool rd71Package(char* buf){
    const char* tag="<packageId>";
    char* p=strstr(buf,tag);
    if(!p || strstr(buf,"<!--"))return false;
    p+=strlen(tag);
    p+=strspn(p," \t\r\n");
    if(strncasecmp(p,"Ludeon.RimWorld",15))return false;
    p+=15;
    p+=strspn(p," \t\r\n");
    return !strncmp(p,"</packageId>",12);
}
static bool rd71Scan(const char* base,FILE* log){
    char path[640],buf[16385];
    if(!base || strlen(base)>550)return false;
    snprintf(path,sizeof path,"%s/Data",base);
    DIR* d=opendir(path);
    bool core=false;
    unsigned seen=0;
    if(d){
        while(auto* e=readdir(d)){
            if(!strcmp(e->d_name,"Core"))core=true;
            ++seen;
        }
        closedir(d);
    }
    snprintf(path,sizeof path,"%s/Data/Core/Defs",base);
    struct stat st{};
    bool defs=!stat(path,&st) && S_ISDIR(st.st_mode);
    snprintf(path,sizeof path,"%s/Data/Core/About/About.xml",base);
    FILE* f=fopen(path,"rb");
    size_t n=0;
    if(f){n=fread(buf,1,sizeof(buf)-1,f);fclose(f);}
    buf[n]=0;
    bool package=rd71Package(buf);
    fprintf(log,"Alpha071 Data entries=%u Core=%d Defs=%d About bytes=%zu packageId literal=%d (not XML validation)\n",seen,int(core),int(defs),n,int(package));
    return core && defs && package;
}
