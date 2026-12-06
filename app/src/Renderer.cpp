#include "Renderer.h"

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <implot.h>

#include <array>
#include <iostream>
#include <stdexcept>
#include <string>

namespace aerosim::viz {

namespace {

constexpr const char* kVertexShaderSrc = R"glsl(
#version 430 core
layout (location = 0) in vec2 aPos;
layout (location = 1) in vec2 aUv;

uniform float uScaleX;
uniform float uScaleY;

out vec2 vUv;

void main() {
  vUv = aUv;
  gl_Position = vec4(aPos.x * uScaleX, aPos.y * uScaleY, 0.0, 1.0);
}
)glsl";

constexpr const char* kFragmentShaderSrc = R"glsl(
#version 430 core
in vec2 vUv;
out vec4 FragColor;

uniform sampler2D uField;
uniform int uColormap;
uniform float uMinVal;
uniform float uMaxVal;

// Google's Turbo colormap polynomial approximation.
vec3 colormapTurbo(float t) {
  const vec4 r = vec4(0.13572138, 4.61539260, -42.66032258, 132.13108234);
  const vec4 g = vec4(0.09140261, 2.19418839, 4.84296658, -14.18503333);
  const vec4 b = vec4(0.10667330, 12.64194608, -60.58204836, 110.36276771);
  const vec2 r2 = vec2(-152.94239396, 59.28637943);
  const vec2 g2 = vec2(4.27729857, 2.82956604);
  const vec2 b2 = vec2(-89.90310912, 27.34824973);

  vec4 t4 = vec4(1.0, t, t * t, t * t * t);
  vec2 t2 = t4.zw * t4.zw;
  return clamp(vec3(
    dot(t4, r) + dot(t2, r2),
    dot(t4, g) + dot(t2, g2),
    dot(t4, b) + dot(t2, b2)
  ), 0.0, 1.0);
}

vec3 colormapViridis(float t) {
  const vec3 c0 = vec3(0.2777, 0.0054, 0.3340);
  const vec3 c1 = vec3(0.1050, 1.4046, 1.3845);
  const vec3 c2 = vec3(-0.3308, 0.2148, 0.0950);
  const vec3 c3 = vec3(-4.6342, -5.7991, -19.3324);
  const vec3 c4 = vec3(6.2282, 14.1799, 56.6905);
  const vec3 c5 = vec3(4.7763, -13.7451, -65.3530);
  const vec3 c6 = vec3(-5.4354, 4.6458, 26.3124);
  return clamp(c0 + t * (c1 + t * (c2 + t * (c3 + t * (c4 + t * (c5 + t * c6))))), 0.0, 1.0);
}

vec3 colormapCoolwarm(float t) {
  const vec3 cool = vec3(0.230, 0.299, 0.754);
  const vec3 mid  = vec3(0.945, 0.945, 0.945);
  const vec3 warm = vec3(0.706, 0.016, 0.150);
  if (t < 0.5) {
    return mix(cool, mid, t * 2.0);
  }
  return mix(mid, warm, (t - 0.5) * 2.0);
}

void main() {
  float value = texture(uField, vUv).r;
  float span = max(uMaxVal - uMinVal, 1e-6);
  float t = clamp((value - uMinVal) / span, 0.0, 1.0);

  vec3 color;
  if (uColormap == 1) {
    color = colormapViridis(t);
  } else if (uColormap == 2) {
    color = colormapCoolwarm(t);
  } else {
    color = colormapTurbo(t);
  }
  FragColor = vec4(color, 1.0);
}
)glsl";

constexpr const char* kStreamVertexShaderSrc = R"glsl(
#version 430 core
layout (location = 0) in vec2 aDomainUv;

uniform float uScaleX;
uniform float uScaleY;

void main() {
  vec2 ndc = (aDomainUv * 2.0 - 1.0) * vec2(uScaleX, uScaleY);
  gl_Position = vec4(ndc, 0.0, 1.0);
}
)glsl";

constexpr const char* kStreamFragmentShaderSrc = R"glsl(
#version 430 core
out vec4 FragColor;

void main() {
  FragColor = vec4(0.96, 0.98, 1.0, 0.88);
}
)glsl";

void GlfwErrorCallback(int error, const char* description) {
  std::cerr << "[GLFW Error " << error << "] " << description << '\n';
}

void FramebufferSizeCallback(GLFWwindow* /*window*/, int width, int height) {
  glViewport(0, 0, width, height);
}

} // namespace

Renderer::Renderer(int width, int height, std::string_view title) {
  glfwSetErrorCallback(GlfwErrorCallback);
  if (glfwInit() != GLFW_TRUE) {
    throw std::runtime_error("Failed to initialize GLFW");
  }

  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
  glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);

  const std::string title_str(title);
  window_ = glfwCreateWindow(width, height, title_str.c_str(), nullptr, nullptr);
  if (window_ == nullptr) {
    glfwTerminate();
    throw std::runtime_error("Failed to create GLFW window");
  }

  glfwMakeContextCurrent(window_);
  glfwSwapInterval(1);
  glfwSetFramebufferSizeCallback(window_, FramebufferSizeCallback);

  if (gladLoadGL(glfwGetProcAddress) == 0) {
    glfwDestroyWindow(window_);
    glfwTerminate();
    throw std::runtime_error("Failed to load OpenGL 4.3 functions via GLAD");
  }

  auto [fb_w, fb_h] = FramebufferSize();
  glViewport(0, 0, fb_w, fb_h);

  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  glLineWidth(2.0f);

  field_shader_ = Shader(kVertexShaderSrc, kFragmentShaderSrc);
  stream_shader_ = Shader(kStreamVertexShaderSrc, kStreamFragmentShaderSrc);
  InitFullscreenQuad();
  InitStreamOverlay();

  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImPlot::CreateContext();
  ImGui::StyleColorsDark();

  ImGui_ImplGlfw_InitForOpenGL(window_, true);
  ImGui_ImplOpenGL3_Init("#version 430");
}

Renderer::~Renderer() {
  ImGui_ImplOpenGL3_Shutdown();
  ImGui_ImplGlfw_Shutdown();
  ImPlot::DestroyContext();
  ImGui::DestroyContext();

  if (stream_vbo_ != 0) glDeleteBuffers(1, &stream_vbo_);
  if (stream_vao_ != 0) glDeleteVertexArrays(1, &stream_vao_);
  if (quad_vbo_ != 0) glDeleteBuffers(1, &quad_vbo_);
  if (quad_vao_ != 0) glDeleteVertexArrays(1, &quad_vao_);
  stream_shader_ = Shader{};
  field_shader_ = Shader{};

  if (window_ != nullptr) {
    glfwDestroyWindow(window_);
  }
  glfwTerminate();
}

void Renderer::InitFullscreenQuad() {
  // Position (x, y) and UV (u, v) for two triangles covering [-1, 1]^2.
  constexpr std::array<float, 24> kQuadVertices = {
      -1.0f, -1.0f, 0.0f, 0.0f,
       1.0f, -1.0f, 1.0f, 0.0f,
       1.0f,  1.0f, 1.0f, 1.0f,
      -1.0f, -1.0f, 0.0f, 0.0f,
       1.0f,  1.0f, 1.0f, 1.0f,
      -1.0f,  1.0f, 0.0f, 1.0f,
  };

  glGenVertexArrays(1, &quad_vao_);
  glGenBuffers(1, &quad_vbo_);

  glBindVertexArray(quad_vao_);
  glBindBuffer(GL_ARRAY_BUFFER, quad_vbo_);
  glBufferData(GL_ARRAY_BUFFER, sizeof(kQuadVertices), kQuadVertices.data(), GL_STATIC_DRAW);

  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), nullptr);

  glEnableVertexAttribArray(1);
  glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float),
                        reinterpret_cast<const void*>(2 * sizeof(float)));

  glBindVertexArray(0);
}

void Renderer::InitStreamOverlay() {
  glGenVertexArrays(1, &stream_vao_);
  glGenBuffers(1, &stream_vbo_);

  glBindVertexArray(stream_vao_);
  glBindBuffer(GL_ARRAY_BUFFER, stream_vbo_);
  glBufferData(GL_ARRAY_BUFFER, 0, nullptr, GL_DYNAMIC_DRAW);

  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(glm::vec2), nullptr);

  glBindVertexArray(0);
}

std::pair<float, float> Renderer::ComputeDomainScale(int field_width, int field_height) const {
  const auto [fb_w, fb_h] = FramebufferSize();
  if (fb_w <= 0 || fb_h <= 0 || field_width <= 0 || field_height <= 0) {
    return {1.0f, 1.0f};
  }

  const float win_aspect = static_cast<float>(fb_w) / static_cast<float>(fb_h);
  const float tex_aspect = static_cast<float>(field_width) / static_cast<float>(field_height);
  if (win_aspect > tex_aspect) {
    return {tex_aspect / win_aspect, 1.0f};
  }
  return {1.0f, win_aspect / tex_aspect};
}

bool Renderer::ShouldClose() const {
  return glfwWindowShouldClose(window_) == GLFW_TRUE;
}

void Renderer::BeginFrame() {
  glfwPollEvents();
  if (glfwGetKey(window_, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
    glfwSetWindowShouldClose(window_, GLFW_TRUE);
  }

  glClearColor(0.08f, 0.09f, 0.11f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);

  ImGui_ImplOpenGL3_NewFrame();
  ImGui_ImplGlfw_NewFrame();
  ImGui::NewFrame();
}

void Renderer::DrawField(const FieldTexture& texture, Colormap colormap, float min_val, float max_val) {
  if (!field_shader_.IsValid() || texture.Width() <= 0 || texture.Height() <= 0) {
    return;
  }

  const auto [scale_x, scale_y] = ComputeDomainScale(texture.Width(), texture.Height());

  field_shader_.Bind();
  texture.Bind(0);
  field_shader_.SetInt("uField", 0);
  field_shader_.SetInt("uColormap", static_cast<int>(colormap));
  field_shader_.SetFloat("uMinVal", min_val);
  field_shader_.SetFloat("uMaxVal", max_val);
  field_shader_.SetFloat("uScaleX", scale_x);
  field_shader_.SetFloat("uScaleY", scale_y);

  glBindVertexArray(quad_vao_);
  glDrawArrays(GL_TRIANGLES, 0, 6);
  glBindVertexArray(0);
}

void Renderer::DrawStreamSegments(std::span<const glm::vec2> segment_endpoints,
                                  int field_width, int field_height) {
  if (!stream_shader_.IsValid() || segment_endpoints.size() < 2) {
    return;
  }

  const auto [scale_x, scale_y] = ComputeDomainScale(field_width, field_height);

  stream_shader_.Bind();
  stream_shader_.SetFloat("uScaleX", scale_x);
  stream_shader_.SetFloat("uScaleY", scale_y);

  glBindVertexArray(stream_vao_);
  glBindBuffer(GL_ARRAY_BUFFER, stream_vbo_);
  glBufferData(GL_ARRAY_BUFFER,
               static_cast<GLsizeiptr>(segment_endpoints.size_bytes()),
               segment_endpoints.data(), GL_DYNAMIC_DRAW);

  glDrawArrays(GL_LINES, 0, static_cast<GLsizei>(segment_endpoints.size()));
  glBindVertexArray(0);
}

void Renderer::EndFrame() {
  ImGui::Render();
  ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
  glfwSwapBuffers(window_);
}

std::pair<int, int> Renderer::FramebufferSize() const {
  int w = 0;
  int h = 0;
  glfwGetFramebufferSize(window_, &w, &h);
  return {w, h};
}

} // namespace aerosim::viz
