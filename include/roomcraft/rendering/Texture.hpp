#pragma once

#include <glad/gl.h>
#include <filesystem>

namespace rc {

class Texture {
public:
    explicit Texture(const std::filesystem::path& path);
    ~Texture();
    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;

    GLuint id() const { return id_; }

private:
    GLuint id_ = 0;
};

}
