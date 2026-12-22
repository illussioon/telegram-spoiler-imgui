#include <telegram_spoiler/imgui_spoiler.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace tg::spoiler {
namespace {
struct Run { const char* b; const char* e; float width; };
// Common chat snippets require no layout allocation. Overflow is only used for
// text with more than 12 wrapped lines, and never stores the actual message.
class Runs {
    std::array<Run,12> small_;
    std::vector<Run> overflow_;
    std::size_t n_ = 0;
public:
    void push_back(Run r) {
        if(n_<small_.size()) small_[n_]=r; else overflow_.push_back(r);
        ++n_;
    }
    std::size_t size() const { return n_; }
    const Run& operator[](std::size_t i) const {
        return i<small_.size() ? small_[i] : overflow_[i-small_.size()];
    }
};
struct Box { float l,t,r,b; };
constexpr float pi2 = 6.28318530718f;
float sq(float x) { return x*x; }
float corner_distance(ImVec2 p, ImVec2 lo, ImVec2 hi) {
    return std::hypot(std::max(std::fabs(lo.x-p.x),std::fabs(hi.x-p.x)),
                      std::max(std::fabs(lo.y-p.y),std::fabs(hi.y-p.y)));
}
std::uint32_t mix(std::uint32_t x) {
    x ^= x >> 16; x *= 0x7feb352du;
    x ^= x >> 15; x *= 0x846ca68bu; return x ^ (x >> 16);
}
float unit(std::uint32_t x) { return float(x >> 8) * (1.f/16777216.f); }
ImU32 scale_alpha(ImU32 c, float a) {
    return (c & ~IM_COL32_A_MASK) | (ImU32(float((c & IM_COL32_A_MASK) >> IM_COL32_A_SHIFT)*a) << IM_COL32_A_SHIFT);
}
bool inside(Box b, ImVec2 p) { return p.x>=b.l && p.x<b.r && p.y>=b.t && p.y<b.b; }

void lines(Runs& out, std::string_view text, float width, float& widest) {
    const char* p = text.empty() ? "" : text.data();
    const char* end = p + text.size();
    ImFont* font = ImGui::GetFont();
    const float size = ImGui::GetFontSize();
    const auto add = [&](const char* b, const char* e) {
        const float w = b==e ? 0.f : ImGui::CalcTextSize(b,e,false,-1.f).x;
        out.push_back({b,e,w}); widest = std::max(widest,w);
    };
    while (true) {
        const char* nl = std::find(p,end,'\n');
        const char* finish = (nl>p && nl[-1]=='\r') ? nl-1 : nl;
        const char* b = p;
        if (b==finish) add(b,b);
        while (b<finish) {
            const char* e = finish;
            if (width>0) {
#if IMGUI_VERSION_NUM >= 19200
                e = font->CalcWordWrapPosition(size,b,finish,width);
#else
                e = font->CalcWordWrapPositionA(size/font->FontSize,b,finish,width);
#endif
                // Upstream may return a byte inside the first non-ASCII glyph
                // when a glyph by itself exceeds the requested width.
                if (e<=b) e=b+1;
                while (e<finish && (static_cast<unsigned char>(*e)&0xc0)==0x80) ++e;
            }
            add(b,e);
            b=e;
            if (b<finish) while (b<finish && (*b==' ' || *b=='\t')) ++b;
        }
        if (nl==end) break;
        p=nl+1;
    }
}

// Paint the cover around the circular hole and submit text ONLY through the
// hole. CPU fine clipping operates on glyph UVs as well as their rectangles:
// translucent panels do not leak all the words underneath during a ripple.
void draw_partial(ImDrawList* dl, const Run& run, Box b, ImVec2 pos, ImVec2 o,
                  float radius, float round, float scale, ImU32 cover, ImU32 ink) {
    // Fractional pixel at typical DPI; bounded cost per visible line.
    const int n=std::clamp(int(std::ceil((b.b-b.t)/std::max(0.75f,scale))),1,48);
    const float h=(b.b-b.t)/float(n);
    const auto fill=[&](float l,float t,float r,float bot){
        if(r>l) dl->AddRectFilled({l,t},{r,bot},cover);
    };
    for(int i=0;i<n;++i){
        const float t=b.t+h*i, bot=i+1==n?b.b:b.t+h*(i+1), y=(t+bot)*.5f;
        const float d=std::max(0.f,std::max(b.t+round-y,y-(b.b-round)));
        const float inset=round-std::sqrt(std::max(0.f,sq(round)-sq(d)));
        const float l=b.l+inset, r=b.r-inset;
        const float rr=sq(radius)-sq(y-o.y);
        if(rr<=0.f){ fill(l,t,r,bot); continue; }
        const float dx=std::sqrt(rr);
        const float left=o.x-dx, right=o.x+dx;
        fill(l,t,std::min(r,left),bot);
        fill(std::max(l,right),t,r,bot);
        const ImVec4 clip{std::max(b.l,left),t,std::min(b.r,right),bot};
        if(clip.z>clip.x)
            dl->AddText(ImGui::GetFont(),ImGui::GetFontSize(),pos,ink,run.b,run.e,0.f,&clip);
    }
}

// A bounded number of deterministic particles. No particle objects, random
// generator, backing texture, timers or backend-specific rendering resources.
void dust(ImDrawList* dl, Box b, std::uint32_t seed, float clock, int nf,
          ImU32 color, bool reduced, bool partial, ImVec2 o, float radius, float scale) {
    const float w=b.r-b.l,h=b.b-b.t;
    for(int i=0;i<nf;++i) {
        const auto a=mix(seed+std::uint32_t(i)*0x9e3779b9u);
        const auto k=mix(a+0x61c88647u);
        const float phase=unit(mix(k))*pi2;
        const float drift=reduced ? 0.f : clock*(.85f+unit(a)*.9f);
        const float s=std::min({scale*(.46f+.46f*unit(k)),w*.18f,h*.18f});
        const float marginX=std::min(w*.43f,2.8f*scale),marginY=std::min(h*.43f,2.6f*scale);
        const float x=b.l+marginX+(w-2*marginX)*unit(a)
            + (reduced?0.f:std::min(marginX-s,scale*1.35f)*std::sin(drift+phase));
        const float y=b.t+marginY+(h-2*marginY)*unit(k)
            + (reduced?0.f:std::min(marginY-s,scale*1.1f)*std::cos(drift+phase));
        const float dx=x-o.x,dy=y-o.y;
        if(partial && dx*dx+dy*dy<=radius*radius) continue;
        const float alpha=.34f+.39f*unit(mix(a^k))+.24f*(.5f+.5f*std::sin(phase+drift));
        dl->AddRectFilled({x-s,y-s},{x+s,y+s},scale_alpha(color,alpha));
    }
}
} // namespace

bool Text(const char* id, std::string_view utf8, State& state,const Style& style,float wrap_width) {
    IM_ASSERT(id && *id);
    const auto top=ImGui::GetCursorScreenPos();
    const float font=ImGui::GetFontSize(), scale=font/16.f;
    const float px=3.f*scale, py=1.4f*scale;
    const float step=font+py*2.f+scale*1.5f;
    if(wrap_width==0.f) wrap_width=std::max(1.f,ImGui::GetContentRegionAvail().x);
    if(wrap_width>0.f) wrap_width=std::max(1.f,wrap_width-2.f*px);
    Runs runs;
    float widest=0.f;
    lines(runs,utf8,wrap_width,widest);
    const ImVec2 extent{std::max(1.f,widest+2*px),step*float(runs.size())-scale*1.5f};
    const auto win=ImGui::GetWindowPos();
    const ImVec2 offset{win.x-ImGui::GetScrollX(),win.y-ImGui::GetScrollY()};
    const ImVec2 local{top.x-offset.x,top.y-offset.y}, last{local.x+extent.x,local.y+extent.y};
    const int frame=ImGui::GetFrameCount();
    if(frame!=state.frame_){
        state.have_previous_=state.frame_>=0 && state.frame_==frame-1;
        state.previous_low_=state.low_; state.previous_high_=state.high_;
        state.low_=local; state.high_=last; state.frame_=frame;
    }else {
        state.low_.x=std::min(state.low_.x,local.x); state.low_.y=std::min(state.low_.y,local.y);
        state.high_.x=std::max(state.high_.x,last.x); state.high_.y=std::max(state.high_.y,last.y);
    }
    const double now=ImGui::GetTime();
    if(state.IsRevealing() && (style.reduced_motion || now-state.start_>=state.seconds_)) state.Reveal();
    const bool open=state.IsRevealed();
    bool pressed=false;
    if(open) ImGui::Dummy(extent);
    else pressed=ImGui::InvisibleButton(id,extent,ImGuiButtonFlags_EnableNav);
    const bool visible=ImGui::IsItemVisible();
    const auto m=ImGui::GetIO().MousePos;
    const auto box_for=[&](std::size_t i) {
        float y=top.y+float(i)*step;
        return Box{top.x,y,top.x+runs[i].width+2*px,y+font+2*py};
    };
    const auto float_line=(m.y-top.y)/step;
    const bool pointer_in_text=float_line>=0 && float_line<float(runs.size()) && [&] {
        auto i=static_cast<std::size_t>(float_line);
        return runs[i].width>0 && inside(box_for(i),m);
    }();
    const bool hover=visible && !open && ImGui::IsItemHovered() && pointer_in_text;
    if(hover) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    const bool focused=!open && ImGui::IsItemFocused() && ImGui::GetIO().NavVisible;
    const bool mouse_activation=pressed && ImGui::IsMouseReleased(ImGuiMouseButton_Left);
    const bool activated=pressed && state.phase_==0 && widest>0 && (!mouse_activation || hover);
    if(activated){
        if(style.reduced_motion || !(style.duration>0.f) || !std::isfinite(style.duration)) state.Reveal();
        else{
            state.phase_=1; state.start_=now; state.seconds_=style.duration;
            state.origin_=mouse_activation ? ImVec2{m.x-offset.x,m.y-offset.y} :
                ImVec2{local.x+extent.x*.5f,local.y+extent.y*.5f};
            state.reach_=corner_distance(state.origin_,state.low_,state.high_);
            if(state.have_previous_)
                state.reach_=std::max(state.reach_,corner_distance(state.origin_,state.previous_low_,state.previous_high_));
        }
    }
    if(!visible || widest==0) return activated;
    const bool anim=state.IsRevealing();
    float radius=0.f;
    const ImVec2 origin{state.origin_.x+offset.x,state.origin_.y+offset.y};
    if(anim){
        state.reach_=std::max(state.reach_,corner_distance(state.origin_,state.low_,state.high_));
        const float t=std::clamp(float((now-state.start_)/state.seconds_),0.f,1.f);
        radius=(state.reach_+scale)*(1.f-(1.f-t)*(1.f-t)); // ease-out
    }
    auto* dl=ImGui::GetWindowDrawList();
    const auto clmin=dl->GetClipRectMin(),clmax=dl->GetClipRectMax();
    const ImU32 cover=ImGui::GetColorU32(style.cover), grains=ImGui::GetColorU32(style.dust);
    const ImU32 ink=style.text ? ImGui::GetColorU32(style.text) : ImGui::GetColorU32(ImGuiCol_Text);
    const float clip_start=std::clamp(std::floor((clmin.y-top.y)/step),0.f,float(runs.size()));
    const float clip_end=std::clamp(std::ceil((clmax.y-top.y)/step),clip_start,float(runs.size()));
    // Divide the budget among visible nonempty lines by their proportion of width.
    float total=0.f;
    for(std::size_t i=std::size_t(clip_start);i<std::size_t(clip_end);++i) total+=runs[i].width;
    const float density=std::min(.72f/std::max(scale,.01f),512.f/std::max(1.f,total));
    const float clock=style.reduced_motion ? 0.f : float(std::fmod(now,4096.));
    const auto seed=ImGui::GetID(id);
    for(std::size_t i=std::size_t(clip_start);i<std::size_t(clip_end);++i){
        const auto& run=runs[i]; if(run.width<=0.f) continue;
        const Box b=box_for(i);
        if(b.l>=clmax.x || b.r<=clmin.x || b.t>=clmax.y || b.b<=clmin.y) continue;
        const ImVec2 pos{b.l+px,b.t+py};
        const bool clear=state.IsRevealed() || (anim && radius>=corner_distance(origin,{b.l,b.t},{b.r,b.b}));
        if(clear){dl->AddText(pos,ink,run.b,run.e); continue;}
        const float nearx=std::clamp(origin.x,b.l,b.r)-origin.x;
        const float neary=std::clamp(origin.y,b.t,b.b)-origin.y;
        const bool part=anim && radius>0.f && sq(nearx)+sq(neary)<sq(radius);
        const float round=std::min({3.4f*scale,(b.r-b.l)*.5f,(b.b-b.t)*.5f});
        if(part) draw_partial(dl,run,b,pos,origin,radius,round,scale,cover,ink);
        else dl->AddRectFilled({b.l,b.t},{b.r,b.b},cover,round);
        const int count=std::clamp(int(std::floor(double(run.width)*double(density))),0,512);
        dust(dl,b,seed^mix(std::uint32_t(i)),clock,count,grains,style.reduced_motion,part,origin,radius,scale);
    }
    if(focused && !state.IsRevealed())
        dl->AddRect(top,{top.x+extent.x,top.y+extent.y},ImGui::GetColorU32(ImGuiCol_NavCursor),3.f*scale);
    return activated;
}
} // namespace tg::spoiler
