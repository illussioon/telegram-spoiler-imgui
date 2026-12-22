// Minimal browser example: JS submits input and draws the real Dear ImGui indexed geometry.
#include "../scene.hpp"
#include <cstddef>
#include <cstdint>
#include <cstdlib>
extern "C" {
#define EX(name) __attribute__((export_name(#name))) name
void* EX(allocate_font)(unsigned n){return std::malloc(n);}
void EX(demo_init)(const void* bytes,int n){
    IMGUI_CHECKVERSION();ImGui::CreateContext(); specimen::configure(bytes,n);
    auto& io=ImGui::GetIO(); unsigned char* p;int w,h;
    io.Fonts->GetTexDataAsAlpha8(&p,&w,&h);io.Fonts->SetTexID((ImTextureID)1);
}
unsigned char* EX(atlas_data)(){unsigned char*p;int w,h;ImGui::GetIO().Fonts->GetTexDataAsAlpha8(&p,&w,&h);return p;}
int EX(atlas_width)(){return ImGui::GetIO().Fonts->TexWidth;}
int EX(atlas_height)(){return ImGui::GetIO().Fonts->TexHeight;}
void EX(pointer)(float x,float y,int down){static int was=0;auto& io=ImGui::GetIO();io.AddMousePosEvent(x,y);if(down!=was){io.AddMouseButtonEvent(0,down!=0);was=down;}}
void EX(key)(int code,int down){static constexpr ImGuiKey keys[]={ImGuiKey_Tab,ImGuiKey_Enter,ImGuiKey_Space,ImGuiMod_Shift,ImGuiKey_LeftArrow,ImGuiKey_RightArrow,ImGuiKey_UpArrow,ImGuiKey_DownArrow};if(unsigned(code)<sizeof(keys)/sizeof(keys[0]))ImGui::GetIO().AddKeyEvent(keys[code],down!=0);}
void EX(focus)(int value){ImGui::GetIO().AddFocusEvent(value!=0);}
void EX(frame)(int w,int h,float dt){auto&io=ImGui::GetIO();io.DisplaySize={float(w),float(h)};io.DeltaTime=dt;ImGui::NewFrame();specimen::draw();ImGui::Render();}
int EX(state)(){return specimen::phase();}
float EX(bound)(int i){auto b=specimen::spoiler_bounds();return i==0?b.x:i==1?b.y:i==2?b.z:b.w;}
int EX(lists)(){return ImGui::GetDrawData()->CmdListsCount;}
const ImDrawList* list(int i){return ImGui::GetDrawData()->CmdLists[i];}
const void* EX(vtx)(int i){return list(i)->VtxBuffer.Data;}
int EX(vtx_bytes)(int i){return list(i)->VtxBuffer.Size*sizeof(ImDrawVert);}
const void* EX(idx)(int i){return list(i)->IdxBuffer.Data;}
int EX(idx_bytes)(int i){return list(i)->IdxBuffer.Size*sizeof(ImDrawIdx);}
int EX(cmds)(int i){return list(i)->CmdBuffer.Size;}
int EX(idx_offset)(int i,int j){return list(i)->CmdBuffer[j].IdxOffset*sizeof(ImDrawIdx);}
int EX(count)(int i,int j){return list(i)->CmdBuffer[j].ElemCount;}
float EX(clip)(int i,int j,int k){auto c=list(i)->CmdBuffer[j].ClipRect;return k==0?c.x:k==1?c.y:k==2?c.z:c.w;}
}
static_assert(sizeof(ImDrawVert)==20 && offsetof(ImDrawVert,pos)==0 && offsetof(ImDrawVert,uv)==8 && offsetof(ImDrawVert,col)==16 && sizeof(ImDrawIdx)==2,"the sample WebGL backend expects the default Dear ImGui vertex/index layout");
