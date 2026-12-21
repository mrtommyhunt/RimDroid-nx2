#pragma once
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <atomic>
static unsigned rd76Level(size_t n,size_t cap){
    if(!cap||!n)return 0;
    for(unsigned level=100;level>=75;level=level==100?95:level==95?90:level==90?75:0)
        if(n==(cap*level+99)/100)return level;
    return 0;
}
static bool rd76Filter(const char* s){
    if(!s)return false;
    if(!strcmp(s,"Alpha035 code publish verified")||!strcmp(s,"Alpha035 code publish begin")||
       !strcmp(s,"CoreCLR: method lookup and ARM64 unwind layout PASS")||
       !strcmp(s,"CoreCLR: all allowed cores native readback PASS")||
       !strcmp(s,"RyuJIT: method bytes verified before nibble map")||
       !strcmp(s,"RyuJIT: branch and jump stub RX readback PASS")||
       !strncmp(s,"CoreCLR: dispatch returning ",28)||!strcmp(s,"CID: slow resolver returned RX target")||
       !strcmp(s,"Alpha078 pacing rapid VI replacement")||!strcmp(s,"Alpha048 Vulkan vkCreateSwapchainKHR result=0")||
       !strncmp(s,"Alpha078 destroyed chain=",25)){
        static std::atomic<unsigned> repeats{0};
        unsigned n=repeats.fetch_add(1,std::memory_order_relaxed);
        return n>=32 && n%4096!=0;
    }
    bool critical=strstr(s,"Alpha078 reservation slots=")||strstr(s,"Alpha078 queue=")||strstr(s,"BLOCKED:")||strstr(s,"FAIL")||strstr(s,"result=-100");
    bool note=strstr(s,"Alpha078 capacity ")||strstr(s,"Alpha078 Data and Mods")||strstr(s,"Alpha078 first chance")||
              strstr(s,"Alpha078 accepted presents=")||strstr(s,"Alpha078 managed OpenDir");
    if(critical||note){
        static std::atomic<unsigned> count{0};
        static std::atomic_flag writing=ATOMIC_FLAG_INIT;
        if((critical||count.fetch_add(1)<512)&&!writing.test_and_set()){
            int saved=errno;
            FILE* f=fopen("sdmc:/switch/waylith-alpha078-report.log","a");
            if(f){fprintf(f,"%.480s\n",s);fclose(f);}
            errno=saved;
            writing.clear();
        }
    }
    return false;
}