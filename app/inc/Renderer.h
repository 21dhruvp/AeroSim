#pragma once

// GLAD must always be included before GLFW.
#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <glm/vec2.hpp>

#include "FieldTexture.h"
#include "Shader.h"

#include <span>
#include <string_view>
#include <utility>

namespace aerosim::viz {

enum class Colormap : int {
  Turbo = 0,
  Viridis = 1,
  Coolwarm = 2,
};

/// Owns the GLFW window, OpenGL 4.3 context, Dear ImGui/ImPlot lifecycle, and field viewport.
class Renderer {
public:
  Renderer(int width = 1440, int height = 900, std::string_view title = "AeroSim — Stage 1 Dummy Visualizer");
  ~Renderer();

  Renderer(const Renderer&) = delete;
  Renderer& operator=(const Renderer&) = delete;
  Renderer(Renderer&&) = delete;
  Renderer& operator=(Renderer&&) = delete;

  [[nodiscard]] bool ShouldClose() const;
  void BeginFrame();
  void DrawField(const FieldTexture& texture, Colormap colormap, float min_val, float max_val);

  /// Draws line-segment pairs in normalized [0, 1]^2 domain coordinates aligned with DrawField.
  void DrawStreamSegments(std::span<const glm::vec2> segment_endpoints,
                          int field_width, int field_height);

  void EndFrame();

  [[nodiscard]] std::pair<int, int> FramebufferSize() const;

private:
  void InitFullscreenQuad();
  void InitStreamOverlay();
  [[nodiscard]] std::pair<float, float> ComputeDomainScale(int field_width, int field_height) const;

  GLFWwindow* window_{nullptr};
  Shader field_shader_;
  Shader stream_shader_;
  GLuint quad_vao_{0};
  GLuint quad_vbo_{0};
  GLuint stream_vao_{0};
  GLuint stream_vbo_{0};
};

} // namespace aerosim::viz
