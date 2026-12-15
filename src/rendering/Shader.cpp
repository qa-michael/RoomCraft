#include "roomcraft/rendering/Shader.hpp"

#include <glm/gtc/type_ptr.hpp>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace rc {
namespace {

GLuint compile(GLenum type, const std::filesystem::path& path) {
    std::ifstream file(path);
    if (!file) throw std::runtime_error("No se pudo abrir el shader: " + path.string());
    std::ostringstream buffer;
    buffer << file.rdbuf();
    const std::string source = buffer.str();
    const char* code = source.c_str();
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &code, nullptr);
    glCompileShader(shader);
    GLint ok;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (ok) return shader;
    GLint length;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
    std::string log(length, '\0');
    glGetShaderInfoLog(shader, length, nullptr, log.data());
    glDeleteShader(shader);
    throw std::runtime_error(path.string() + ": " + log.c_str());
}

}

Shader::Shader(const std::filesystem::path& vertex, const std::filesystem::path& fragment) {
    const GLuint vs = compile(GL_VERTEX_SHADER, vertex);
    GLuint fs;
    try {
        fs = compile(GL_FRAGMENT_SHADER, fragment);
    } catch (...) {
        glDeleteShader(vs);
        throw;
    }
    program_ = glCreateProgram();
    glAttachShader(program_, vs);
    glAttachShader(program_, fs);
    glLinkProgram(program_);
    glDetachShader(program_, vs);
    glDetachShader(program_, fs);
    glDeleteShader(vs);
    glDeleteShader(fs);
    GLint ok;
    glGetProgramiv(program_, GL_LINK_STATUS, &ok);
    if (!ok) {
        GLint length;
        glGetProgramiv(program_, GL_INFO_LOG_LENGTH, &length);
        std::string log(length, '\0');
        glGetProgramInfoLog(program_, length, nullptr, log.data());
        glDeleteProgram(program_);
        throw std::runtime_error(vertex.string() + " + " + fragment.string() + ": " + log.c_str());
    }
}

Shader::~Shader() { glDeleteProgram(program_); }
void Shader::use() const { glUseProgram(program_); }
GLint Shader::location(const char* name) {
    const auto it = uniforms_.find(name);
    if (it != uniforms_.end()) return it->second;
    return uniforms_.emplace(name, glGetUniformLocation(program_, name)).first->second;
}
void Shader::set(const char* name, int value) { glUniform1i(location(name), value); }
void Shader::set(const char* name, float value) { glUniform1f(location(name), value); }
void Shader::set(const char* name, const glm::vec2& value) { glUniform2fv(location(name), 1, glm::value_ptr(value)); }
void Shader::set(const char* name, const glm::vec3& value) { glUniform3fv(location(name), 1, glm::value_ptr(value)); }
void Shader::set(const char* name, const glm::mat3& value) { glUniformMatrix3fv(location(name), 1, GL_FALSE, glm::value_ptr(value)); }
void Shader::set(const char* name, const glm::mat4& value) { glUniformMatrix4fv(location(name), 1, GL_FALSE, glm::value_ptr(value)); }

}
