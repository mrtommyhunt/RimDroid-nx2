// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <sys/stat.h>
#include <stdio.h>
#include <unistd.h>
#include <errno.h>
#include <stdlib.h>
static bool rd68Folders(const char* base){
    const char* paths[]={"UserData","UserData/Saves","UserData/Config","UserData/ShaderCache","UserData/ShaderCache/Layouts",
        "Ludeon Studios","Ludeon Studios/RimWorld by Ludeon Studios",
        "Ludeon Studios/RimWorld by Ludeon Studios/ShaderCache"};
    for(auto leaf:paths){
        char path[512];
        int n=snprintf(path,sizeof path,"%s/%s",base,leaf);
        if(n<0 || size_t(n)>=sizeof path)return false;
        struct stat st{};
        if((mkdir(path,0700)!=0 && errno!=EEXIST) || stat(path,&st)!=0 || !S_ISDIR(st.st_mode))return false;
        char probe[560];
        snprintf(probe,sizeof probe,"%s/.waylith-test-XXXXXX",path);
        int fd=mkstemp(probe);
        if(fd<0)return false;
        bool ok=write(fd,"1",1)==1;
        if(close(fd)!=0)ok=false;
        if(unlink(probe)!=0 || !ok)return false;
    }
    return true;
}

