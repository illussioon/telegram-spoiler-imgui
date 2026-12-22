#include "scene.hpp"
#include <telegram_spoiler/imgui_spoiler.hpp>
#include <algorithm>
#include <cmath>

namespace {
constexpr ImU32 C(int r,int g,int b,int a=255){ return IM_COL32(r,g,b,a); }
constexpr ImU32 bg=C(16,22,31), panel=C(23,32,44), line=C(53,67,83), muted=C(158,174,190), ink=C(235,241,244), mint=C(134,223,196);
ImFont *body,*heading,*micro;
tg::spoiler::State state;
bool slow=false, reduced=false;
ImVec4 bounds{};
void at(float x,float y){ImGui::SetCursorScreenPos(ImVec2(x,y));}
void mark(ImDrawList* d,float x,float y){for(int i=0;i<3;++i)d->AddLine({x+i*5,y+10-i*2},{x+i*5+3,y+2-i},mint,2);}
void text(ImDrawList* d,ImFont* f,float x,float y,ImU32 color,const char* s){
    d->AddText(f,f->FontSize,{std::round(x),std::round(y)},color,s);
}
}

namespace specimen {
void configure(const void* bytes,int count) {
    auto& io=ImGui::GetIO();
    io.IniFilename=nullptr;io.LogFilename=nullptr;io.ConfigFlags|=ImGuiConfigFlags_NavEnableKeyboard;
    auto font=[&](float px)->ImFont* {
        ImFontConfig cfg; cfg.FontDataOwnedByAtlas=false;cfg.SizePixels=px;
        if(bytes && count>0)return io.Fonts->AddFontFromMemoryTTF(const_cast<void*>(bytes),count,px,&cfg);
        return io.Fonts->AddFontDefault(&cfg);
    };
    body=font(18); heading=font(38); micro=font(15);
    auto& s=ImGui::GetStyle();s.WindowPadding={0,0};s.WindowBorderSize=0;s.FramePadding={13,6};
    s.FrameRounding=5;s.Colors[ImGuiCol_WindowBg]=ImGui::ColorConvertU32ToFloat4(bg);
    s.Colors[ImGuiCol_Text]=ImGui::ColorConvertU32ToFloat4(ink);
    s.Colors[ImGuiCol_Button]={.15f,.22f,.27f,1};s.Colors[ImGuiCol_ButtonHovered]={.19f,.31f,.36f,1};
    s.Colors[ImGuiCol_ButtonActive]={.16f,.38f,.38f,1};
    s.Colors[ImGuiCol_CheckMark]=ImGui::ColorConvertU32ToFloat4(mint);
}
int phase(){return state.IsRevealed()?2:state.IsRevealing()?1:0;}
ImVec4 spoiler_bounds(){return bounds;}
void draw() {
    const auto sz=ImGui::GetIO().DisplaySize;
    ImGui::SetNextWindowPos({0,0});ImGui::SetNextWindowSize(sz);
    ImGui::Begin("Spoiler specimen",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoBringToFrontOnFocus);
    auto*d=ImGui::GetWindowDrawList();
    const bool narrow=sz.x<650;const float gutter=narrow?18.f:std::max(36.f,(sz.x-804.f)*.5f);
    const float r=sz.x-gutter,w=r-gutter,top=32,cy=172;
    mark(d,gutter,top+2);text(d,micro,gutter+25,top-1,mint,"FIELDNOTES  /  INTERFACE LAB");
    if(!narrow)text(d,micro,r-155,top-1,muted,"DEAR IMGUI    /    001");
    d->AddLine({gutter,top+32},{r,top+32},line);
    text(d,heading,gutter,top+54,ink,"Message spoilers");
    text(d,body,gutter,top+104,muted,"Click the dust to reveal the hidden message.");
    const float px=gutter+20, bubblex=px+4, bubblew=std::min(w-48,550.f);
    const float textx=bubblex+20;
    float y=cy+76;float available=std::max(28.f,bubblew-40);
    const float rowH=ImGui::GetTextLineHeight();
    const char* secret="Meet me by the observatory at midnight.\nBring the blue notebook.";
    const float secretH=std::max(2*rowH,ImGui::CalcTextSize(secret,nullptr,false,available).y);
    const float bubbleH=92+secretH, panelBottom=y+bubbleH+24;
    d->AddRectFilled({gutter,cy},{r,panelBottom},panel,12);
    d->AddRect({gutter,cy},{r,panelBottom},line,12);
    d->AddCircleFilled({px+17,cy+30},14,C(39,76,75));
    d->AddCircle({px+17,cy+30},6,mint,0,1.5f);
    d->AddCircleFilled({px+17,cy+30},2.2f,mint);
    text(d,body,px+42,cy+18,ink,"Saved notes");
    if(!narrow)text(d,micro,r-148,cy+21,muted,"MESSAGE PREVIEW");
    d->AddLine({gutter,cy+58},{r,cy+58},line);
    d->AddRectFilled({bubblex,y},{bubblex+bubblew,y+bubbleH},C(34,52,68),10);
    text(d,micro,textx,y+12,mint,"MIRA   /   21:04");
    text(d,body,textx,y+39,ink,"One last detail before you go:");
    ImGui::PushFont(body);
    at(textx,y+67);
    tg::spoiler::Style style;
    style.cover=C(55,93,119);style.dust=C(206,230,238);style.text=ink;
    style.duration=slow?2.2f:.60f;style.reduced_motion=reduced;
    tg::spoiler::Text("##message-secret",secret,state,style,available);
    auto lo=ImGui::GetItemRectMin(),hi=ImGui::GetItemRectMax();bounds={lo.x,lo.y,hi.x,hi.y};
    ImGui::PopFont();
    float f=panelBottom+30;
    text(d,micro,gutter,f,muted,"PLAYBACK");
    at(gutter,f+27);
    if(ImGui::Button("Hide again"))state.Reset();
    ImGui::SameLine(0,16);ImGui::Checkbox("Slow motion",&slow);
    if(narrow)at(gutter,f+72);else ImGui::SameLine(0,16);
    ImGui::Checkbox("Reduced motion",&reduced);
    const float statusY=f+(narrow?124:85);
    d->AddLine({gutter,statusY},{r,statusY},line);
    d->AddCircleFilled({gutter+4,statusY+23},3.5f,phase()==0?muted:mint);
    const char* status=phase()==0?"01   /   HIDDEN":phase()==1?"02   /   REVEALING":"03   /   REVEALED";
    text(d,micro,gutter+17,statusY+14,muted,status);
    if(!narrow)text(d,micro,r-168,statusY+14,muted,"C++17   /   DRAW LIST");
    ImGui::End();
}
}
