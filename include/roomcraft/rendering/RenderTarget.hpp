#pragma once

#include <glad/gl.h>

namespace rc {

class RenderTarget {
public:
    RenderTarget();
    ~RenderTarget();
    RenderTarget(const RenderTarget&) = delete;
    RenderTarget& operator=(const RenderTarget&) = delete;

    void bind(int width, int height);
    GLuint color() const { return color_; }

private:
    GLuint framebuffer_{};
    GLuint color_{};
    GLuint depth_{};
    int width_ = 0;
    int height_ = 0;
};

}
