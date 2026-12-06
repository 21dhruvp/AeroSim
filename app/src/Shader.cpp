#include "Shader.h"

#include <iostream>
#include <string>
#include <utility>

namespace aerosim::viz {

Shader::Shader(std::string_view vertex_src, std::string_view fragment_src) {
  const GLuint vert = CompileStage(GL_VERTEX_SHADER, vertex_src);
  const GLuint frag = CompileStage(GL_FRAGMENT_SHADER, fragment_src);
  if (vert == 0 || frag == 0) {
    if (vert != 0) glDeleteShader(vert);
    if (frag != 0) glDeleteShader(frag);
    return;
  }

  program_id_ = glCreateProgram();
  glAttachShader(program_id_, vert);
  glAttachShader(program_id_, frag);
  glLinkProgram(program_id_);

  GLint linked = GL_FALSE;
  glGetProgramiv(program_id_, GL_LINK_STATUS, &linked);
  if (linked != GL_TRUE) {
    GLint log_len = 0;
    glGetProgramiv(program_id_, GL_INFO_LOG_LENGTH, &log_len);
    std::string log(static_cast<size_t>(log_len), '\0');
    glGetProgramInfoLog(program_id_, log_len, nullptr, log.data());
    std::cerr << "[Shader] Link error:\n" << log << '\n';
    glDeleteProgram(program_id_);
    program_id_ = 0;
  }

  glDeleteShader(vert);
  glDeleteShader(frag);
}

Shader::~Shader() {
  if (program_id_ != 0) {
    glDeleteProgram(program_id_);
  }
}

Shader::Shader(Shader&& other) noexcept
    : program_id_(std::exchange(other.program_id_, 0)) {}

Shader& Shader::operator=(Shader&& other) noexcept {
  if (this != &other) {
    if (program_id_ != 0) {
      glDeleteProgram(program_id_);
    }
    program_id_ = std::exchange(other.program_id_, 0);
  }
  return *this;
}

void Shader::Bind() const {
  glUseProgram(program_id_);
}

void Shader::SetInt(std::string_view name, int value) const {
  const std::string key(name);
  glUniform1i(glGetUniformLocation(program_id_, key.c_str()), value);
}

void Shader::SetFloat(std::string_view name, float value) const {
  const std::string key(name);
  glUniform1f(glGetUniformLocation(program_id_, key.c_str()), value);
}

GLuint Shader::CompileStage(GLenum type, std::string_view source) {
  const GLuint shader = glCreateShader(type);
  const char* ptr = source.data();
  const auto len = static_cast<GLint>(source.size());
  glShaderSource(shader, 1, &ptr, &len);
  glCompileShader(shader);

  GLint compiled = GL_FALSE;
  glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
  if (compiled != GL_TRUE) {
    GLint log_len = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &log_len);
    std::string log(static_cast<size_t>(log_len), '\0');
    glGetShaderInfoLog(shader, log_len, nullptr, log.data());
    std::cerr << "[Shader] Compile error:\n" << log << '\n';
    glDeleteShader(shader);
    return 0;
  }
  return shader;
}

} // namespace aerosim::viz
