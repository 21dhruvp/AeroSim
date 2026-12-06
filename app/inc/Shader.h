#pragma once

#include <glad/gl.h>
#include <string_view>

namespace aerosim::viz {

/// RAII wrapper for an OpenGL shader program compiled from vertex and fragment sources.
class Shader {
public:
  Shader() = default;
  Shader(std::string_view vertex_src, std::string_view fragment_src);
  ~Shader();

  Shader(const Shader&) = delete;
  Shader& operator=(const Shader&) = delete;
  Shader(Shader&& other) noexcept;
  Shader& operator=(Shader&& other) noexcept;

  void Bind() const;
  void SetInt(std::string_view name, int value) const;
  void SetFloat(std::string_view name, float value) const;
  [[nodiscard]] bool IsValid() const noexcept { return program_id_ != 0; }

private:
  static GLuint CompileStage(GLenum type, std::string_view source);
  GLuint program_id_{0};
};

} // namespace aerosim::viz
