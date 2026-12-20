// SPDX-License-Identifier: GPL-3.0-or-later
static std::atomic<Handle> rd38DisplayOwner{INVALID_HANDLE};
static const char* rd38Stage="Starting CoreCLR";
static size_t rd38Previous=0;
static void rd38Draw(const char* label){
    if(rd38DisplayOwner.load()!=threadGetCurHandle())return;
    rd38Stage=label;
    rd38Previous=rd12::published.load(std::memory_order_acquire);
    consoleClear();
    printf("\n   WAYLITH    /    ALPHA 038\n\n   RimWorld startup\n\n   %s\n\n   Methods published   %zu\n   Registered workers   %u\n\n   Startup diagnostics   /   Kaihen\n",
        label,rd38Previous,rd12::workers.count());
    consoleUpdate(nullptr);
}
static void rd38Release(){
    if(rd38DisplayOwner.load()==threadGetCurHandle()){
        rd38DisplayOwner.store(INVALID_HANDLE);
        consoleExit(nullptr);
    }
}
struct Rd38ConsoleLifetime {~Rd38ConsoleLifetime(){rd38Release();}};
static void rd38Progress(const char* assembly,const char* method){
    if(rd38DisplayOwner.load()!=threadGetCurHandle() || !assembly || !method)return;
    if(!strcmp(assembly,"Brutal.Vulkan") ||
       (!strcmp(assembly,"Waylith.Windowing") && strcmp(method,"FromEntryAssembly"))){
        WaylithStartupTrace("Alpha038 releasing startup console for graphics");
        rd38Release();
        return;
    }
    if(!strcmp(assembly,"RimWorld")){
        if(!strcmp(method,"Main"))return rd38Draw("Compiling RimWorld Main");
        if(!strcmp(method,"InitLogger"))return rd38Draw("Preparing logging");
        if(!strcmp(method,"GetLocalAppDataLow"))return rd38Draw("Locating game data");
        if(!strcmp(method,"LoadWindowIcon"))return rd38Draw("Preparing window icon");
    }
    if(rd12::published.load()>=rd38Previous+50)rd38Draw(rd38Stage);
}
