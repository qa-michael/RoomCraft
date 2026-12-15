#include "roomcraft/core/Window.hpp"

#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <algorithm>
#include <cstdio>
#include <stdexcept>

namespace rc {

Window::Window(bool visible) {
    glfwSetErrorCallback([](int code, const char* description) {
        std::fprintf(stderr, "GLFW %d: %s\n", code, description);
    });
    if (!glfwInit()) {
        throw std::runtime_error("No se pudo iniciar GLFW.");
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
    glfwWindowHint(GLFW_VISIBLE, visible ? GLFW_TRUE : GLFW_FALSE);
    constexpr int minWidth = 860, minHeight = 590;
    int width = 1360, height = 820;
    if (const auto monitor = glfwGetPrimaryMonitor()) {
        int workWidth, workHeight;
        glfwGetMonitorWorkarea(monitor, nullptr, nullptr, &workWidth, &workHeight);
        width = std::clamp(workWidth - 40, minWidth, width);
        height = std::clamp(workHeight - 42, minHeight, height);
    }
    window_ = glfwCreateWindow(width, height, "RoomCraft", nullptr, nullptr);
    if (!window_) {
        glfwTerminate();
        throw std::runtime_error("No se pudo crear un contexto OpenGL 4.1 Core.");
    }
    glfwMakeContextCurrent(window_);
    if (!gladLoadGL(glfwGetProcAddress) || !GLAD_GL_VERSION_4_1) {
        glfwDestroyWindow(window_);
        glfwTerminate();
        throw std::runtime_error("OpenGL 4.1 Core no está disponible.");
    }
    glfwSetWindowSizeLimits(window_, minWidth, minHeight, GLFW_DONT_CARE, GLFW_DONT_CARE);
    glfwSwapInterval(visible ? 1 : 0);
}

Window::~Window() {
    glfwDestroyWindow(window_);
    glfwTerminate();
}

std::pair<int, int> Window::framebufferSize() const {
    int width, height;
    glfwGetFramebufferSize(window_, &width, &height);
    return {width, height};
}

void Window::setCursorCaptured(bool capture) {
    glfwSetInputMode(window_, GLFW_CURSOR, capture ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
}

bool Window::shouldClose() const { return glfwWindowShouldClose(window_); }
void Window::swapBuffers() const { glfwSwapBuffers(window_); }

}
