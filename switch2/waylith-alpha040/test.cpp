// SPDX-License-Identifier: GPL-3.0-or-later
#include "cleanup.h"
#include <cassert>
int main(){
    const char* owner="Brutal.Stb.dll";
    const char* target="com.rlabrecque.steamworks.net.dll";
    const unsigned token=0x0600002c;
    uint8_t sig[]={0,1,1,15,1};
    auto check=[&](unsigned n){return rd40::cleanup(owner,target,true,token,"stb","stbi_image_free",sig,n);};
    assert(check(5));
    for(unsigned n=0;n<5;n++)assert(!check(n));
    assert(!rd40::cleanup(owner,target,true,token+1,"stb","stbi_image_free",sig,5));
    assert(!rd40::cleanup(owner,target,true,token,"stb","stbi_load_from_memory",sig,5));
    assert(!rd40::cleanup(owner,target,true,token,"other","stbi_image_free",sig,5));
    assert(!rd40::cleanup("other",target,true,token,"stb","stbi_image_free",sig,5));
    assert(!rd40::cleanup(owner,"other",true,token,"stb","stbi_image_free",sig,5));
    assert(rd40::cleanup(owner,owner,false,token,"stb","stbi_image_free",sig,5));
    sig[3]=24;assert(check(4) && !check(5));
    sig[2]=8;assert(!check(4));
}
