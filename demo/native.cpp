#include "scene.hpp"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include <GLFW/glfw3.h>
#include <fstream>
#include <iterator>
#include <vector>

int main(){
    if(!glfwInit())return 1;
#ifdef __APPLE__
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,2);
    glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT,GL_TRUE);
    const char* glsl="#version 150";
#else
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,0);
    const char* glsl="#version 130";
#endif
    GLFWwindow* w=glfwCreateWindow(960,600,"Message spoilers / Dear ImGui",nullptr,nullptr);
    if(!w){glfwTerminate();return 2;}glfwMakeContextCurrent(w);glfwSwapInterval(1);
    IMGUI_CHECKVERSION();ImGui::CreateContext();
    std::ifstream f(TG_DEMO_FONT_PATH,std::ios::binary);
    std::vector<char> bytes{std::istreambuf_iterator<char>(f),{}};
    specimen::configure(bytes.empty()?nullptr:bytes.data(),static_cast<int>(bytes.size()));
    if(!ImGui_ImplGlfw_InitForOpenGL(w,true)||!ImGui_ImplOpenGL3_Init(glsl)){ImGui::DestroyContext();glfwDestroyWindow(w);glfwTerminate();return 3;}
    while(!glfwWindowShouldClose(w)){
        glfwPollEvents();ImGui_ImplOpenGL3_NewFrame();ImGui_ImplGlfw_NewFrame();ImGui::NewFrame();
        specimen::draw();ImGui::Render();int x,y;glfwGetFramebufferSize(w,&x,&y);
        glViewport(0,0,x,y);glClearColor(.06f,.08f,.12f,1);glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());glfwSwapBuffers(w);
    }
    ImGui_ImplOpenGL3_Shutdown();ImGui_ImplGlfw_Shutdown();ImGui::DestroyContext();glfwDestroyWindow(w);glfwTerminate();
}
