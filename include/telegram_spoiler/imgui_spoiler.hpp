#pragma once
#include <imgui.h>
#include <string_view>

namespace tg::spoiler {
struct Style {
    ImU32 cover = IM_COL32(0, 0, 0, 0); // no line fill; particles sit on the caller's background
    ImU32 dust  = IM_COL32(212, 232, 242, 245);
    ImU32 text  = 0; // inherit ImGuiCol_Text when zero
    float duration = 0.42f; // seconds; zero = instant
    bool reduced_motion = false; // static dust and instant reveal
};

class State {
public:
    void Reset() noexcept { *this = State{}; }
    void Reveal() noexcept { phase_ = 2; }
    bool IsRevealed() const noexcept { return phase_ == 2; }
    bool IsRevealing() const noexcept { return phase_ == 1; }
private:
    friend bool Text(const char*, std::string_view, State&, const Style&, float);
    unsigned char phase_ = 0;
    int frame_ = -1;
    ImVec2 low_{}, high_{}, previous_low_{}, previous_high_{}, origin_{};
    bool have_previous_ = false;
    double start_ = 0;
    float reach_ = 0.f, seconds_ = 0.f;
};

// A unique ID per item; share a State among fragments in the SAME window to
// reveal them together. Returns true only on the activating item/frame. Call
// inside Begin()/End() when Begin() returns true, as with other ImGui widgets.
// wrap_width: 0 = remaining content width; negative = explicit newlines only.
// This is visual masking, not a mechanism to protect the original string.
bool Text(const char* id, std::string_view utf8_text, State& state,
          const Style& style = {}, float wrap_width = 0.f);
#if defined(__cpp_char8_t)
// Accept u8 literals and strings in C++20 without asking callers for a cast.
inline bool Text(const char* id, std::u8string_view text, State& state,
                 const Style& style = {}, float wrap_width = 0.f) {
    const char* data = text.empty() ? "" : reinterpret_cast<const char*>(text.data());
    return Text(id, std::string_view{data, text.size()}, state, style, wrap_width);
}
#endif
} // namespace tg::spoiler
