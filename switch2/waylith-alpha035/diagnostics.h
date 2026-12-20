
// SPDX-License-Identifier: GPL-3.0-or-later
extern "C" void Rd35Compile(const char* assembly,const char* method,unsigned token){
    char line[320];
    snprintf(line,sizeof line,"Alpha035 compile thread=%x module=%.100s method=%.120s token=%08x",
        unsigned(threadGetCurHandle()),assembly?assembly:"?",method?method:"?",token);
    WaylithStartupTrace(line);
}
extern "C" void Rd35Write(int fd,int size,int console,int result,int error){
    char line[180];
    snprintf(line,sizeof line,"Alpha035 write %s thread=%x fd=%d bytes=%d console=%d result=%d errno=%d",
        result==-2?"begin":"end",unsigned(threadGetCurHandle()),fd,size,console,result,error);
    WaylithStartupTrace(line);
}
