
edit(bank,'#include "interop.h"', '''#include "interop.h"
extern "C" uint64_t WaylithPoll84(void);
static bool valid84(const char* image84,const char* library84,const char* entry84,const uint8_t* signature84,unsigned length84){
    return image84 && !strcmp(image84,"Waylith.Windowing.dll") && library84 && !strcmp(library84,"waylith_input84") &&
        entry84 && !strcmp(entry84,"WaylithPoll84") && length84==3 && signature84 &&
        signature84[0]==0 && signature84[1]==0 && signature84[2]==11;
}''')
edit(bank,'    bool allowed=zip79 ||','''    const bool input84=valid84(image,lib,name,sig40,len40) && target36 &&
       !strcmp(target36,shared?"com.rlabrecque.steamworks.net.dll":"Waylith.Windowing.dll");
    if(name && !strcmp(name,"WaylithPoll84")){fprintf(output,"Alpha084 input eligible=%d target=%s shared=%d\\n",int(input84),target36?target36:"?",int(shared!=nullptr));fflush(output);}
    bool allowed=input84 || zip79 ||''')
edit(bank,'    if(rd49::owner(image,token,lib,name) && rd49::signature(sig,len)){','''    if(valid84(image,lib,name,sig,len)){
        WaylithStartupTrace("Alpha084 verified input binding");
        return (const void*)WaylithPoll84;
    }
    if(rd49::owner(image,token,lib,name) && rd49::signature(sig,len)){''')
