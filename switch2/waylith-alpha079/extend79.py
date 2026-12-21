
shutil.copyfile(here/'compression79.h',host/'compression79.h')
edit(bank,'#include "interop.h"','#include "interop.h"\n#include "compression79.h"')
edit(bank,'    bool allowed=font59 ||',r'''    const bool zip79=rd79::allow(image,target36,shared!=nullptr,token,lib,name,sig40,len40);
    if(rd79::eq(lib,"libSystem.IO.Compression.Native")){
        char line79[192];
        snprintf(line79,sizeof line79,"Alpha079 compression %.96s token=%08x approved=%d",name?name:"?",token,int(zip79));
        WaylithStartupTrace(line79);
    }
    bool allowed=zip79 || font59 ||''')
io=r/'src/native/libs/System.Native/pal_io.c'
edit(io,'(path && strstr(path,"Vulkan"))','(path && (strstr(path,"Vulkan") || strstr(path,"Expansion") || strstr(path,"/TextureCache/installs/")))')
subprocess.check_call(['git','-C',str(r),'diff','--check'])
