// SPDX-License-Identifier: GPL-3.0-or-later
#ifdef RD57_TEST
static unsigned fps92(){return 20;}
static unsigned target92(){return 1;}
#else
extern "C" unsigned fps92();
extern "C" unsigned target92();
#endif
static void overlay92(){
    auto* vp=ImGui::GetMainViewport();
    if(vp->Size.x<100 || vp->Size.y<100)return;
    auto* d=ImGui::GetForegroundDrawList();
    float sx=vp->Size.x/1280.f,sy=vp->Size.y/720.f;
    auto point=[&](float x,float y){return ImVec2(vp->Pos.x+x*sx,vp->Pos.y+y*sy);};
    auto box=[&](float x,float y,float w,float h,ImU32 color){
        d->AddRectFilled(point(x,y),point(x+w,y+h),color);
    };
    // Pixel glyphs avoid font loading in the overlay.
    const unsigned glyph[]={075557,026227,071747,071717,055711,074717,074757,071111,075757,075717,074744,075744,074717};
    auto digit=[&](int x,unsigned value,ImU32 color){
        for(int y=0;y<5;y++)for(int i=0;i<3;i++)
            if(glyph[value]&(1u<<(14-y*3-i)))box(x+2*i,11+2*y,2,2,color);
    };
    unsigned n=fps92();
    if(n>999)n=999;
    box(7,7,56,18,IM_COL32(7,12,19,205));
    if(n>=100)digit(11,n/100,IM_COL32_WHITE);
    if(n>=10)digit(19,n/10%10,IM_COL32_WHITE);
    digit(27,n%10,IM_COL32_WHITE);
    for(int i=0;i<3;i++)digit(37+8*i,10+i,IM_COL32(116,235,212,255));
    unsigned t=target92();
    if(t==1 || t==2){
        float x=t==1?160:1119,y=t==1?90:629;
        d->AddCircleFilled(point(x,y),29*sy,IM_COL32(0,0,0,230));
        d->AddCircle(point(x,y),21*sy,IM_COL32(255,211,40,255),32,3*sy);
        box(x-15,y-1,31,3,IM_COL32_WHITE);box(x-1,y-15,3,31,IM_COL32_WHITE);
    }
}
