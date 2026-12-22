#pragma once
#include <imgui.h>

namespace specimen {
void configure(const void* font_bytes = nullptr, int font_size = 0);
void draw();
int phase(); // 0 hidden, 1 revealing, 2 revealed
ImVec4 spoiler_bounds();
}
