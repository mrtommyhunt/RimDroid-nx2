// SPDX-License-Identifier: GPL-3.0-or-later
// Included into the owned PAL mapper translation unit, using existing
// reserve/commit/query/unmap. No generated pointer escapes this probe.
extern "C" void WaylithStartupTrace(const char*) __attribute__((weak));
extern "C" int WaylithVerifyTemplate(void (*generate)(uint8_t*,uint8_t*,size_t),
                                    size_t size,size_t stubSize,const char* label){
    constexpr size_t Bank=0x4000, Image=2*Bank;
    if(!generate||!label||size!=Bank)return 1;
    if(!((!strcmp(label,"CallCountingStub")&&stubSize==40)||(!strcmp(label,"StubPrecode")&&stubSize==24)))return 1;
    char message[160];
    snprintf(message,sizeof message,"actual %s generator: begin isolated 16 KiB RX / 16 KiB RW publication",label);
    if(WaylithStartupTrace)WaylithStartupTrace(message);
    unsigned char* staging=static_cast<unsigned char*>(calloc(1,Image));
    if(!staging)return 1;
    bool ok=false;
    {
        Lock lock;
        Record* r=reserve(Image);
        if(r){
            // Only audited ARM64 generators with no data callback reach here.
            // The RX address is the intended final base, not the staging pointer.
            // Their release ARM64 branch copies preassembled relative code.
            generate(staging,static_cast<uint8_t*>(r->base),Bank);
            // Stub size is not a divisor of 16 KiB (40 or 24 bytes).
            // Check every generated slot, unused tail and separate data bank.
            const size_t used=(Bank/stubSize)*stubSize;
            bool layout=true,nonzero=false;
            for(size_t i=0;i<stubSize;i++)nonzero|=staging[i]!=0;
            for(size_t off=stubSize;off<used;off+=stubSize)layout&=!memcmp(staging,staging+off,stubSize);
            for(size_t i=used;i<Image;i++)layout&=staging[i]==0;
            const KaihenJitImageRange ranges[]={{0,Bank,Perm_Rx,0},{Bank,Bank,Perm_Rw,0}};
            if(layout&&nonzero&&commit(*r,staging,ranges,2,MapNone,true)){
                auto* x=static_cast<unsigned char*>(r->base);
                armICacheInvalidate(x,Bank);
                ok=query(x,Bank,Perm_Rx)&&query(x+Bank,Bank,Perm_Rw)&&
                    !memcmp(x,staging,Bank)&&!memcmp(x+Bank,staging+Bank,Bank);
                // No execution, no published runtime pointer, no readers or aliases.
                // Entire immutable test mapping is reclaimed before returning.
                unmap(*r);
            }else release(*r);
        }
    }
    free(staging);
    snprintf(message,sizeof message,"actual %s generator image %s; no thunk invoked or retained",label,ok?"PASS":"FAIL");
    if(WaylithStartupTrace)WaylithStartupTrace(message);
    return ok?0:1;
}
