// Real Dear ImGui frames and input events. No renderer backend, images or
// test-engine internals needed. Use checks that also run in Release builds.
#include <telegram_spoiler/imgui_spoiler.hpp>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>
namespace ts = tg::spoiler;
#define CHECK(e) do { if (!(e)) { std::fprintf(stderr,"line %d: %s\n",__LINE__,#e); std::exit(1); } } while (0)
struct Sample {
    ImVec2 lo{}, hi{};
    bool clicked{}, focused{};
    std::vector<ImDrawVert> verts;
    int ink(ImU32 c) const { return int(std::count_if(verts.begin(),verts.end(),[&](auto v){return v.col==c;})); }
    bool identical(const Sample& o) const {
        if(verts.size()!=o.verts.size()) return false;
        for(std::size_t i=0;i<verts.size();++i) {
            const auto& a=verts[i];const auto& b=o.verts[i];
            if(a.pos.x!=b.pos.x||a.pos.y!=b.pos.y||a.col!=b.col) return false;
        }
        return true;
    }
};
struct Scene {
    ts::State one,group,other,off;
    ts::Style style;
    Sample a,b,c,d,hidden;
    bool focus=false;
    Scene() {
        IMGUI_CHECKVERSION();ImGui::CreateContext();
        auto& io=ImGui::GetIO();
        io.ConfigFlags|=ImGuiConfigFlags_NavEnableKeyboard;
        io.DisplaySize={640,480};io.IniFilename=nullptr;io.LogFilename=nullptr;
        unsigned char* pix=nullptr;int w=0,h=0;io.Fonts->GetTexDataAsRGBA32(&pix,&w,&h);
        style.text=IM_COL32(11,197,21,255);style.duration=.5f;
    }
    ~Scene(){ ImGui::DestroyContext(); }
    Sample item(const char* id,const char* s,ts::State& state,float width=0){
        auto* dl=ImGui::GetWindowDrawList();const int n=dl->VtxBuffer.Size;
        Sample result;result.clicked=ts::Text(id,s,state,style,width);
        result.focused=ImGui::IsItemFocused();
        result.lo=ImGui::GetItemRectMin();result.hi=ImGui::GetItemRectMax();
        if(dl->VtxBuffer.Size>n)
            result.verts.assign(dl->VtxBuffer.Data+n,dl->VtxBuffer.Data+dl->VtxBuffer.Size);
        return result;
    }
    void run(float delta=1.f/60.f){
        auto& io=ImGui::GetIO();io.DeltaTime=delta;ImGui::NewFrame();
        ImGui::SetNextWindowPos({10,10});ImGui::SetNextWindowSize({600,445});
        ImGui::Begin("test",nullptr,ImGuiWindowFlags_NoDecoration);
        if(focus){ImGui::SetKeyboardFocusHere();focus=false;}
        a=item("##primary","The telegram spoiler wraps across words and another line.",one,123);
        b=item("##group-first","one",group);ImGui::SameLine();
        c=item("##group-second","two",group);
        d=item("##independent","UTF-8: Кор и снег ##literal!\nline two",other,-1);
        ImGui::PushClipRect({0,0},{1,1},true);hidden=item("##clipped","no particles here",off);
        ImGui::PopClipRect();
        ImGui::End();ImGui::Render();
    }
    void click(ImVec2 p) {
        auto& io=ImGui::GetIO();io.AddMousePosEvent(p.x,p.y);run();
        io.AddMouseButtonEvent(0,true);run();io.AddMouseButtonEvent(0,false);run();
    }
};
int main() {
    {
        Scene s;s.run();s.run();
        CHECK(s.a.hi.y-s.a.lo.y>s.b.hi.y-s.b.lo.y); // actually wrapped
        CHECK(s.a.verts.size()>0 && s.a.ink(s.style.text)==0 && s.hidden.verts.empty());
        // With default styling an empty space between particles must show the
        // host surface, not a hard-coded button-colored rectangle. Turn dust
        // off to isolate the backing layer; hidden glyphs must stay omitted.
        const ts::Style defaults=s.style;
        s.style.dust=0;s.run();
        CHECK(s.a.verts.empty() && !s.a.clicked);
        // Existing integrations can still specify a tinted backing.
        s.style.cover=IM_COL32(55,93,119,169);s.run();
        CHECK(s.a.ink(s.style.cover)>0 && s.a.ink(s.style.text)==0);
        s.style=defaults;s.run();
        const auto animated=s.a;s.run(.1f);CHECK(!s.a.identical(animated));
        s.style.reduced_motion=true;s.run();const auto before=s.a;s.run(.1f);
        CHECK(s.a.identical(before));s.style.reduced_motion=false;
        const auto mouse=ImVec2{s.a.lo.x+5,s.a.lo.y+6};
        s.click(mouse);CHECK(s.a.clicked && s.one.IsRevealing() && !s.one.IsRevealed());
        CHECK(s.a.ink(s.style.text)==0);
        s.run(.045f);CHECK(s.a.ink(s.style.text)>0 && s.one.IsRevealing());
        const auto mid=s.a;
        for(const auto& v:mid.verts)
            if(v.col==s.style.text) CHECK(v.pos.x<mouse.x+42); // no leak outside narrow ripple
        s.run(.6f);CHECK(s.one.IsRevealed() && s.a.ink(s.style.text)>mid.ink(s.style.text)/30);
        CHECK(!s.group.IsRevealed() && !s.other.IsRevealing());
        s.click({s.c.lo.x+4,s.c.lo.y+4});CHECK(s.c.clicked && !s.b.clicked && s.group.IsRevealing());
        s.run(.6f);CHECK(s.b.ink(s.style.text)>0 && s.c.ink(s.style.text)>0);
        CHECK(s.d.ink(s.style.text)==0 && !s.other.IsRevealed());
        s.group.Reset(); s.one.Reset();s.run();
        CHECK(!s.group.IsRevealing() && s.b.ink(s.style.text)==0 && s.a.ink(s.style.text)==0);
        s.style.reduced_motion=true;
        s.click({s.b.lo.x+5,s.b.lo.y+5});CHECK(s.b.clicked && s.group.IsRevealed());
        CHECK(s.b.ink(s.style.text)>0 && s.c.ink(s.style.text)>0);
        s.other.Reveal();s.run();CHECK(s.d.ink(s.style.text)>0);
    }
    for(auto key:{ImGuiKey_Space,ImGuiKey_Enter}){
        Scene s;s.run();s.run();
        auto& io=ImGui::GetIO(); io.AddKeyEvent(ImGuiKey_Tab,true);s.run();
        io.AddKeyEvent(ImGuiKey_Tab,false);s.run();s.run();
        if(!s.a.focused){s.focus=true;s.run();s.run();}
        CHECK(s.a.focused && io.NavVisible);
        ImGui::GetIO().AddKeyEvent(key,true);s.run();CHECK(s.a.clicked && s.one.IsRevealing());
        ImGui::GetIO().AddKeyEvent(key,false);s.run();CHECK(!s.a.clicked);
    }
    std::puts("Headless ImGui input, clipped reveal geometry, grouping, reduced motion, keyboard and reset: PASS");
}
