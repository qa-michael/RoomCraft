#pragma once

#include <utility>

struct GLFWwindow;

namespace rc {

class Window {
public:
    explicit Window(bool visible = true);
    ~Window();
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    GLFWwindow* handle() const { return window_; }
    std::pair<int, int> framebufferSize() const;
    void setCursorCaptured(bool capture);
    bool shouldClose() const;
    void swapBuffers() const;

private:
    GLFWwindow* window_{};
};

}
