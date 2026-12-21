// SPDX-License-Identifier: GPL-3.0-or-later
// Waylith ABI reference: Lazzarov/Colony-NX, port/platform/graphics/ui (1723ccb8).
#include "imgui.h"
#include "imgui_internal.h"
#include "misc/freetype/imgui_freetype.h"
#include <cstdio>
#include <cstring>
#include <atomic>
#include <cstdint>
extern "C" void WaylithStartupTrace(const char*);
static_assert(IMGUI_VERSION_NUM==19220 && sizeof(ImWchar)==4 && sizeof(ImDrawIdx)==2);
static_assert(sizeof(ImGuiIO)==3064 && sizeof(ImGuiPlatformIO)==328);
static_assert(offsetof(ImGuiContext,ActiveIdMouseButton)==5640);
static_assert(offsetof(ImGuiContext,ActiveIdClickOffset)==5644);
static_assert(offsetof(ImGuiContext,TempKeychordName)==11256);
static_assert(sizeof(ImGuiContext)==11320 && offsetof(ImGuiContext,ActiveIdWindow)==5656);
static_assert(sizeof(ImDrawData)==72 && sizeof(ImDrawList)==224 && sizeof(ImDrawCmd)==72 && sizeof(ImDrawVert)==20);
static_assert(sizeof(ImFontAtlas)==736 && sizeof(ImFontGlyph)==44 && sizeof(ImFontBaked)==104 && sizeof(ImTextureData)==88);
namespace {
using V=ImVec2;
using D=ImDrawList;
using A=ImFontAtlas;
using U=uint32_t;
struct Tex { ImTextureData* p; ImTextureID id; };
static_assert(sizeof(Tex)==sizeof(ImTextureRef) && offsetof(Tex,id)==offsetof(ImTextureRef,_TexID));
ImTextureRef native(Tex t){ ImTextureRef r(t.id);r._TexData=t.p;return r; }
struct XY {float x,y;};
XY xy(V p){return {p.x,p.y};}
void allocators(ImGuiMemAllocFunc a,ImGuiMemFreeFunc f,void* u){
    if(!a || !f){WaylithStartupTrace("Alpha057 invalid allocator pair");return;}
    ImGui::SetAllocatorFunctions(a,f,u);
    WaylithStartupTrace("Alpha057 ImGui allocator callbacks installed");
}
ImGuiContext* context(A* shared){
    WaylithStartupTrace("Alpha057 ImGui CreateContext begin");
    auto* c=ImGui::CreateContext(shared);
    WaylithStartupTrace(c?"Alpha057 ImGui context created":"Alpha057 ImGui context failed");
    return c;
}
void render(){
    ImGui::Render();
    static std::atomic_flag once=ATOMIC_FLAG_INIT;
    if(!once.test_and_set()){
        auto* data=ImGui::GetDrawData();
        char s[128];snprintf(s,sizeof s,"Alpha057 ImGui render lists=%d vertices=%d",data?data->CmdListsCount:-1,data?data->TotalVtxCount:-1);
        WaylithStartupTrace(s);
    }
}
const ImFontLoader* loader59(){
    auto* loader=ImGuiFreeType::GetFontLoader();
    WaylithStartupTrace(loader?"Alpha071 FreeType loader returned":"Alpha071 FreeType loader null");
    return loader;
}
void atlas59(A* atlas,const ImFontLoader* loader){
    WaylithStartupTrace("Alpha071 installing font atlas loader");
    atlas->SetFontLoader(loader);
    WaylithStartupTrace("Alpha071 font atlas loader installed");
}
void select67(ImGuiContext* ctx){
    static std::atomic_flag once=ATOMIC_FLAG_INIT;
    const bool first=!once.test_and_set();
    if(first)WaylithStartupTrace("Alpha071 SetCurrentContext begin");
    ImGui::SetCurrentContext(ctx);
    if(first)WaylithStartupTrace(ImGui::GetCurrentContext()==ctx ?
        "Alpha071 SetCurrentContext readback PASS":"Alpha071 SetCurrentContext readback FAIL");
}
struct Api { const char* name; const void* ptr; };
#define EX(name,...) {#name,reinterpret_cast<const void*>(__VA_ARGS__)}
const Api ui[]={
 EX(SetAllocatorFunctions,allocators),EX(CreateContext,context),EX(Render,render),
 EX(GetVersion,ImGui::GetVersion),EX(MemAlloc,+[](size_t n){
    void* p=ImGui::MemAlloc(n);
    static std::atomic_flag once=ATOMIC_FLAG_INIT;
    if(!once.test_and_set())WaylithStartupTrace(p?"Alpha071 MemAlloc returned":"Alpha071 MemAlloc null");
    return p;
 }),EX(MemFree,+[](void* p){
    ImGui::MemFree(p);
    static std::atomic_flag once=ATOMIC_FLAG_INIT;
    if(!once.test_and_set())WaylithStartupTrace("Alpha071 MemFree returned");
 }),
 EX(GetCurrentContext,ImGui::GetCurrentContext),EX(SetCurrentContext,select67),
 EX(DestroyContext,ImGui::DestroyContext),EX(GetIO,+[](){return &ImGui::GetIO();}),
 EX(GetPlatformIO,+[](){return &ImGui::GetPlatformIO();}),
 EX(NewFrame,+[](){static std::atomic_flag first=ATOMIC_FLAG_INIT;bool log=!first.test_and_set();if(log)WaylithStartupTrace("Alpha071 NewFrame begin");ImGui::NewFrame();if(log)WaylithStartupTrace("Alpha071 NewFrame returned");}),EX(EndFrame,ImGui::EndFrame),EX(GetDrawData,ImGui::GetDrawData),
 EX(GetBackgroundDrawList,+[](ImGuiViewport* p){return ImGui::GetBackgroundDrawList(p);}),
 EX(GetDrawListSharedData,ImGui::GetDrawListSharedData),
 EX(GetFontTexUvWhitePixel,+[](){return xy(ImGui::GetFontTexUvWhitePixel());}),
 EX(ImDrawList_SetDrawListSharedData,+[](D*d,ImDrawListSharedData*s){d->_SetDrawListSharedData(s);}),
 EX(ImDrawList_ClearFreeMemory,+[](D*d){d->_ClearFreeMemory();}),
 EX(ImDrawList_ResetForNewFrame,+[](D*d){d->_ResetForNewFrame();}),
 EX(ImDrawList_PushClipRect,+[](D*d,const V*a,const V*b,uint8_t i){d->PushClipRect(*a,*b,i!=0);}),
 EX(ImDrawList_PopClipRect,+[](D*d){d->PopClipRect();}),
 EX(ImDrawList_GetClipRectMin,+[](D*d){return xy(d->GetClipRectMin());}),
 EX(ImDrawList_GetClipRectMax,+[](D*d){return xy(d->GetClipRectMax());}),
 EX(ImDrawList_PushTexture,+[](D*d,Tex t){d->PushTexture(native(t));}),
 EX(ImDrawList_PopTexture,+[](D*d){d->PopTexture();}),
 EX(ImDrawList_AddImage,+[](D*d,Tex t,const V*a,const V*b,const V*u,const V*v,U c){d->AddImage(native(t),*a,*b,*u,*v,c);}),
 EX(ImDrawList_AddLine,+[](D*d,const V*a,const V*b,U c,float w){d->AddLine(*a,*b,c,w);}),
 EX(ImDrawList_AddRect,+[](D*d,const V*a,const V*b,U c,float r,int f,float w){d->AddRect(*a,*b,c,r,f,w);}),
 EX(ImDrawList_AddRectFilled,+[](D*d,const V*a,const V*b,U c,float r,int f){d->AddRectFilled(*a,*b,c,r,f);}),
 EX(ImDrawList_AddQuadFilled,+[](D*d,const V*a,const V*b,const V*c,const V*e,U col){d->AddQuadFilled(*a,*b,*c,*e,col);}),
 EX(ImDrawList_PrimReserve,+[](D*d,int i,int v){d->PrimReserve(i,v);}),
 EX(ImDrawList_PrimVtx,+[](D*d,const V*p,const V*u,U c){d->PrimVtx(*p,*u,c);}),
 EX(ImDrawList_PrimRectUV,+[](D*d,const V*a,const V*b,const V*u,const V*v,U c){d->PrimRectUV(*a,*b,*u,*v,c);}),
 EX(ImDrawList_PrimQuadUV,+[](D*d,const V*a,const V*b,const V*c,const V*e,const V*f,const V*g,const V*h,const V*i,U col){d->PrimQuadUV(*a,*b,*c,*e,*f,*g,*h,*i,col);}),
 EX(ImFontAtlas_SetFontLoader,atlas59),
 EX(ImFontAtlas_AddFontDefault,+[](A*a,const ImFontConfig*c){auto* result=a->AddFontDefault(c);WaylithStartupTrace(result?"Alpha071 AddFontDefault returned":"Alpha071 AddFontDefault null");return result;}),
 EX(ImFontAtlas_AddFontFromFileTTF,+[](A*a,const char*p,float size,const ImFontConfig*c,const U*r){auto* result=a->AddFontFromFileTTF(p,size,c,r);WaylithStartupTrace(result?"Alpha071 AddFontFromFileTTF returned":"Alpha071 AddFontFromFileTTF null");return result;}),
 EX(ImFontAtlas_AddFontFromMemoryTTF,+[](A*a,void*p,int n,float size,const ImFontConfig*c,const U*r){auto* result=a->AddFontFromMemoryTTF(p,n,size,c,r);WaylithStartupTrace(result?"Alpha071 AddFontFromMemoryTTF returned":"Alpha071 AddFontFromMemoryTTF null");return result;}),
 EX(ImFontAtlas_RemoveFont,+[](A*a,ImFont*f){a->RemoveFont(f);}),
 EX(ImFont_GetFontBaked,+[](ImFont*f,float s,float d){return f->GetFontBaked(s,d);}),
 EX(ImFont_IsGlyphInFont,+[](ImFont*f,U c){return uint8_t(f->IsGlyphInFont(c));}),
 EX(ImFontBaked_FindGlyph,+[](ImFontBaked*f,U c){return f->FindGlyph(c);}),
 EX(ImFontBaked_FindGlyphNoFallback,+[](ImFontBaked*f,U c){return f->FindGlyphNoFallback(c);}),
 EX(ImTextureData_GetPixelsAt,+[](ImTextureData*t,int x,int y){return t->GetPixelsAt(x,y);}),
 EX(ImTextureData_SetTexID,+[](ImTextureData*t,ImTextureID id){t->SetTexID(id);}),
 EX(ImTextureData_SetStatus,+[](ImTextureData*t,int s){t->SetStatus((ImTextureStatus)s);})
};
}
extern "C" const void* Rd57Gui(const char* lib,const char* name){
    if(!lib||!name)return nullptr;
    const void* p=nullptr;
    if(!strcmp(lib,"imgui")){
        for(const auto& api:ui)if(!strcmp(api.name,name)){p=api.ptr;break;}
    }else if(!strcmp(lib,"imgui_freetype") && !strcmp(name,"GetFontLoader"))p=(const void*)loader59;
    char s[180];snprintf(s,sizeof s,"Alpha057 UI %.30s/%.100s resolved=%d",lib,name,int(p!=nullptr));WaylithStartupTrace(s);
    return p;
}
#ifdef RD57_TEST
#include <cassert>
extern "C" void WaylithStartupTrace(const char* s){puts(s);}
int main(){
    assert(!Rd57Gui("imgui","unknown") && !Rd57Gui("other","Render"));
    for(auto& a:ui)assert(Rd57Gui("imgui",a.name)==a.ptr);
    auto* c=context(nullptr);assert(c);
    auto selectCtx=(void(*)(ImGuiContext*))Rd57Gui("imgui","SetCurrentContext");
    auto current=(ImGuiContext*(*)())Rd57Gui("imgui","GetCurrentContext");
    assert(selectCtx && current && current()==c);
    auto* second=ImGui::CreateContext();assert(second && second!=c);
    selectCtx(second);assert(current()==second);
    selectCtx(nullptr);assert(current()==nullptr);
    selectCtx(c);assert(current()==c);
    ImGui::DestroyContext(second);assert(current()==c);
    auto alloc=(void*(*)(size_t))Rd57Gui("imgui","MemAlloc");
    auto release=(void(*)(void*))Rd57Gui("imgui","MemFree");
    assert(alloc && release && !Rd57Gui("imgui_freetype","MemAlloc"));
    void* bytes=alloc(64);assert(bytes);memset(bytes,42,64);release(bytes);
    auto& io=ImGui::GetIO();io.DisplaySize={1280,720};io.DeltaTime=1.f/60;io.IniFilename=nullptr;
    io.BackendFlags|=ImGuiBackendFlags_RendererHasTextures;
    assert(!Rd57Gui("imgui","GetFontLoader"));
    auto get=(const ImFontLoader*(*)())Rd57Gui("imgui_freetype","GetFontLoader");
    auto set=(void(*)(A*,const ImFontLoader*))Rd57Gui("imgui","ImFontAtlas_SetFontLoader");
    assert(get && set);
    auto* loader=get();assert(loader);set(io.Fonts,loader);
    assert(((ImFont*(*)(A*,const ImFontConfig*))Rd57Gui("imgui","ImFontAtlas_AddFontDefault"))(io.Fonts,nullptr));
    ((void(*)())Rd57Gui("imgui","NewFrame"))();ImGui::GetBackgroundDrawList()->AddRectFilled({1,1},{32,32},0xffffffff);
    ((void(*)())Rd57Gui("imgui","Render"))();assert(((ImDrawData*(*)())Rd57Gui("imgui","GetDrawData"))()->TotalVtxCount>=4);ImGui::DestroyContext(c);
    puts("Alpha057 FreeType and UI draw data PASS");
}
#endif

