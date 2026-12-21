
edit(bank,'#include "interop.h"', '''#include "interop.h"
extern "C" uint64_t WaylithPoll84(void);
static bool valid84(const char* image84,const char* library84,const char* entry84,const uint8_t* signature84,unsigned length84){
    return image84 && !strcmp(image84,"Waylith.Windowing.dll") && library84 && !strcmp(library84,"waylith_input84") &&
        entry84 && !strcmp(entry84,"WaylithPoll84") && length84==3 && signature84 &&
        signature84[0]==0 && signature84[1]==0 && signature84[2]==11;
}''')
edit(bank,'    bool allowed=zip79 ||','''    const bool input84=valid84(image,lib,name,sig40,len40) && target36 &&
       !strcmp(target36,shared?"com.rlabrecque.steamworks.net.dll":"Waylith.Windowing.dll");
    if(name && !strcmp(name,"WaylithPoll84")){fprintf(output,"Alpha085 input eligible=%d target=%s shared=%d\\n",int(input84),target36?target36:"?",int(shared!=nullptr));fflush(output);}
    bool allowed=input84 || zip79 ||''')
edit(bank,'    if(rd49::owner(image,token,lib,name) && rd49::signature(sig,len)){','''    if(valid84(image,lib,name,sig,len)){
        WaylithStartupTrace("Alpha085 verified input binding");
        return (const void*)WaylithPoll84;
    }
    if(rd49::owner(image,token,lib,name) && rd49::signature(sig,len)){''')

# Authorize only this import at the early filter. Rd15Gate and Rd33Image
# still run before the signature-checked binding below.
early='!rd49::eq(name,"setenv")'
edit(bank,early,early+' && !(rd49::eq(lib,"waylith_input84") && rd49::eq(name,"WaylithPoll84"))')
edit(bank,'    if(valid84(image,lib,name,sig,len)){',r'''    if(rd49::eq(lib,"waylith_input84") && rd49::eq(name,"WaylithPoll84")){
        fprintf(output,"Alpha085 lookup owner=%s token=%08x signature=",image?image:"?",token);
        for(unsigned i=0;sig && i<len && i<12;i++)fprintf(output,"%02x",unsigned(sig[i]));
        fprintf(output,"\\n");fflush(output);
    }
    if(valid84(image,lib,name,sig,len)){'''.replace('\\\\n','\\n'))
for file85 in [*host.glob('*.cpp'),*host.glob('*.h')]:
    data85=file85.read_text()
    if 'Waylith alpha080' in data85:
        file85.write_text(data85.replace('Waylith alpha080','Waylith alpha085'))
service85=bank.read_text().split('extern "C" const void* Rd33Service(')[-1].split('auto api=rd33::classify')[0]
assert service85.index('rd49::eq(lib,"waylith_input84")') < service85.index('Rd15Gate();') < service85.index('Rd33Image(base,n,token)') < service85.index('if(valid84(image,lib,name,sig,len))')
