#pragma once

#include "roomcraft/rendering/ModelData.hpp"
#include <glad/gl.h>

namespace rc {

class Mesh {
public:
    Mesh(const std::vector<Vertex>& vertices, const std::vector<std::uint32_t>& indices,
         GLenum primitive = GL_TRIANGLES);
    ~Mesh();
    Mesh(Mesh&& other) noexcept;
    Mesh& operator=(Mesh&&) = delete;
    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;

    void draw() const;

private:
    GLuint vao_ = 0;
    GLuint vbo_ = 0;
    GLuint ebo_ = 0;
    GLsizei count_;
    GLenum primitive_;
};

}
