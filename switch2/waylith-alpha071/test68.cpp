#include "paths68.h"
#include <cassert>
#include <cstring>
int main(){
    char base[]="./waylith68-XXXXXX";
    char cwd[4096];assert(getcwd(cwd,sizeof cwd));
    assert(mkdtemp(base));
    assert(chdir(base)==0);
    assert(rd68Folders("."));
    FILE* f=fopen("UserData/Saves/keep","w");assert(f);fputs("x",f);fclose(f);
    assert(rd68Folders("."));
    f=fopen("UserData/Saves/keep","r");assert(f && fgetc(f)=='x');fclose(f);
    assert(!rmdir("UserData/Config"));
    f=fopen("UserData/Config","w");assert(f);fclose(f);
    assert(!rd68Folders("."));
    assert(!unlink("UserData/Config") && !unlink("UserData/Saves/keep"));
    assert(!rmdir("UserData/ShaderCache/Layouts"));
    assert(!rmdir("UserData/Saves") && !rmdir("UserData/ShaderCache") && !rmdir("UserData"));
    assert(!rmdir("Ludeon Studios/RimWorld by Ludeon Studios/ShaderCache"));
    assert(!rmdir("Ludeon Studios/RimWorld by Ludeon Studios") && !rmdir("Ludeon Studios"));
    assert(!chdir(cwd) && !rmdir(base));
}
