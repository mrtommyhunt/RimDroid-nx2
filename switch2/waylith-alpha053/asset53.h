// SPDX-License-Identifier: GPL-3.0-or-later
#include <string.h>
static const char* Rd53Path(const char* path){
    if(path && (!strcmp(path,"sdmc:/switch/Assets.zip") || !strcmp(path,"/switch/Assets.zip") ||
        !strcmp(path,"/sdmc:/switch/Assets.zip")))return "/switch/waylith-alpha030-game/Assets.zip";
    return path;
}
