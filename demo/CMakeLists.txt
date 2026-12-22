# The library needs only Dear ImGui. These dependencies belong exclusively to the native GUI example.
if(NOT TG_SPOILER_IMGUI_DIR OR NOT EXISTS "${TG_SPOILER_IMGUI_DIR}/backends/imgui_impl_glfw.cpp")
  message(FATAL_ERROR "For the desktop demo, set TG_SPOILER_IMGUI_DIR to the matching Dear ImGui source checkout (including backends).")
endif()
find_package(glfw3 3.3 REQUIRED)
find_package(OpenGL REQUIRED)
add_executable(telegram_spoiler_demo native.cpp scene.cpp
  "${TG_SPOILER_IMGUI_DIR}/backends/imgui_impl_glfw.cpp"
  "${TG_SPOILER_IMGUI_DIR}/backends/imgui_impl_opengl3.cpp")
target_include_directories(telegram_spoiler_demo PRIVATE "${TG_SPOILER_IMGUI_DIR}/backends")
target_link_libraries(telegram_spoiler_demo PRIVATE telegram_spoiler::imgui glfw OpenGL::GL ${CMAKE_DL_LIBS})
target_compile_definitions(telegram_spoiler_demo PRIVATE TG_DEMO_FONT_PATH="${TG_SPOILER_IMGUI_DIR}/misc/fonts/Karla-Regular.ttf")
