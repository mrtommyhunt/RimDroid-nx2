
// SPDX-License-Identifier: GPL-3.0-or-later
extern "C" void Rd41Exception(unsigned depth,unsigned hr,const char* ns,const char* type,const char* msg){
    char line[520];
    snprintf(line,sizeof line,"Alpha041 exception thread=%x depth=%u hr=0x%08x %.60s.%.80s message=%.240s",
        unsigned(threadGetCurHandle()),depth,hr,ns?ns:"",type?type:"?",msg&&msg[0]?msg:"<no stored message>");
    WaylithStartupTrace(line);
}
extern "C" void Rd41Reference(const char* owner,const char* ns,const char* target,const char* name){
    char line[360];
    snprintf(line,sizeof line,"Alpha041 initializer %.80s references %.64s.%.80s::%.80s",
        owner?owner:"?",ns?ns:"",target?target:"?",name?name:"?");
    WaylithStartupTrace(line);
}
