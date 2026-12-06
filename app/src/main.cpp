#include "FieldTexture.h"
#include "Renderer.h"

#include <glm/vec2.hpp>
#include <imgui.h>
#include <implot.h>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <vector>

namespace {

struct DummyParams {
  int res_index{1}; // 0: 128x64, 1: 256x128, 2: 512x256
  int colormap_index{0};
  bool paused{false};
  float flow_speed{0.65f};
  int stream_rows{16};
  int pulses_per_row{14};
  float streak_length{0.035f};
  float min_val{0.0f};
  float max_val{2.0f};
};

struct SmokeParticle {
  float x{0.0f};
  float y{0.0f};
};

/// Populates the background scalar field with a uniform horizontal speed u = flow_speed.
void PopulateConstantHorizontalField(int width, int height, float flow_speed,
                                     std::vector<float>& out_field) {
  out_field.assign(static_cast<size_t>(width) * static_cast<size_t>(height), flow_speed);
}

/// Seeds horizontal smoke rakes at evenly spaced y heights across [0, 1].
void SeedSmokeRakes(int rows, int pulses_per_row, std::vector<SmokeParticle>& particles) {
  particles.clear();
  particles.reserve(static_cast<size_t>(rows) * static_cast<size_t>(pulses_per_row));

  for (int row = 0; row < rows; ++row) {
    const float y = (static_cast<float>(row) + 0.5f) / static_cast<float>(rows);
    for (int col = 0; col < pulses_per_row; ++col) {
      const float x = static_cast<float>(col) / static_cast<float>(pulses_per_row);
      particles.push_back({x, y});
    }
  }
}

void AdvanceAndBuildStreaks(std::vector<SmokeParticle>& particles, float flow_speed, float dt,
                            float streak_length, std::vector<glm::vec2>& out_segments) {
  out_segments.clear();
  out_segments.reserve(particles.size() * 2);

  // Scale domain velocity so 1.0 flow_speed crosses the tunnel in ~2 seconds.
  const float dx = flow_speed * 0.5f * dt;

  for (auto& p : particles) {
    p.x = std::fmod(p.x + dx, 1.0f);
    if (p.x < 0.0f) {
      p.x += 1.0f;
    }

    const float tail_x = std::max(0.0f, p.x - streak_length);
    out_segments.emplace_back(tail_x, p.y);
    out_segments.emplace_back(p.x, p.y);
  }
}

} // namespace

int main() {
  try {
    aerosim::viz::Renderer renderer;
    aerosim::viz::FieldTexture field_texture;

    DummyParams params;
    constexpr int kWidths[] = {128, 256, 512};
    constexpr int kHeights[] = {64, 128, 256};

    std::vector<float> field_buffer;
    std::vector<SmokeParticle> particles;
    std::vector<glm::vec2> smoke_segments;
    std::vector<float> profile_y;
    std::vector<float> profile_u;

    int active_rows = params.stream_rows;
    int active_pulses = params.pulses_per_row;
    SeedSmokeRakes(active_rows, active_pulses, particles);

    double last_time = glfwGetTime();

    while (!renderer.ShouldClose()) {
      const double now = glfwGetTime();
      const float dt = static_cast<float>(now - last_time);
      last_time = now;

      if (active_rows != params.stream_rows || active_pulses != params.pulses_per_row) {
        active_rows = params.stream_rows;
        active_pulses = params.pulses_per_row;
        SeedSmokeRakes(active_rows, active_pulses, particles);
      }

      const int grid_w = kWidths[params.res_index];
      const int grid_h = kHeights[params.res_index];
      PopulateConstantHorizontalField(grid_w, grid_h, params.flow_speed, field_buffer);
      field_texture.Upload(grid_w, grid_h, field_buffer);

      AdvanceAndBuildStreaks(particles, params.paused ? 0.0f : params.flow_speed, dt,
                             params.streak_length, smoke_segments);

      // Extract vertical profile u(y) at mid-channel x for ImPlot.
      profile_y.resize(static_cast<size_t>(grid_h));
      profile_u.resize(static_cast<size_t>(grid_h));
      const int mid_col = grid_w / 2;
      for (int y = 0; y < grid_h; ++y) {
        profile_y[static_cast<size_t>(y)] =
            (static_cast<float>(y) + 0.5f) / static_cast<float>(grid_h);
        profile_u[static_cast<size_t>(y)] =
            field_buffer[static_cast<size_t>(y) * static_cast<size_t>(grid_w) +
                         static_cast<size_t>(mid_col)];
      }

      renderer.BeginFrame();

      renderer.DrawField(field_texture, static_cast<aerosim::viz::Colormap>(params.colormap_index),
                         params.min_val, params.max_val);
      renderer.DrawStreamSegments(smoke_segments, grid_w, grid_h);

      ImGui::SetNextWindowPos(ImVec2(16.0f, 16.0f), ImGuiCond_FirstUseEver);
      ImGui::SetNextWindowSize(ImVec2(390.0f, 520.0f), ImGuiCond_FirstUseEver);
      if (ImGui::Begin("Stage 1 — Uniform Horizontal Flow")) {
        ImGui::Text("FPS: %.1f (%.2f ms)", ImGui::GetIO().Framerate,
                    1000.0f / (ImGui::GetIO().Framerate > 0.0f ? ImGui::GetIO().Framerate : 1.0f));
        ImGui::Text("Grid: %d x %d | Smoke Rakes: %d", grid_w, grid_h, params.stream_rows);
        ImGui::Separator();

        if (ImGui::Button(params.paused ? "Play" : "Pause")) {
          params.paused = !params.paused;
        }
        ImGui::SameLine();
        if (ImGui::Button("Re-seed Streams")) {
          SeedSmokeRakes(active_rows, active_pulses, particles);
        }

        const char* res_labels[] = {"128 x 64", "256 x 128", "512 x 256"};
        ImGui::Combo("Grid Resolution", &params.res_index, res_labels, 3);

        const char* cmap_labels[] = {"Turbo", "Viridis", "Coolwarm"};
        ImGui::Combo("Colormap", &params.colormap_index, cmap_labels, 3);

        ImGui::SliderFloat("Horizontal Speed (u)", &params.flow_speed, 0.0f, 2.0f);
        ImGui::SliderInt("Y Stream Rows", &params.stream_rows, 4, 40);
        ImGui::SliderInt("Pulses per Row", &params.pulses_per_row, 4, 32);
        ImGui::SliderFloat("Streak Length", &params.streak_length, 0.005f, 0.07f);
        ImGui::SliderFloat("Range Min", &params.min_val, 0.0f, 1.0f);
        ImGui::SliderFloat("Range Max", &params.max_val, 0.5f, 3.0f);

        ImGui::Separator();
        if (ImPlot::BeginPlot("Vertical Profile u(y)", ImVec2(-1.0f, 200.0f))) {
          ImPlot::SetupAxes("u (Horizontal Speed)", "Normalized Y");
          ImPlot::SetupAxisLimits(ImAxis_X1, params.min_val, params.max_val, ImGuiCond_Always);
          ImPlot::SetupAxisLimits(ImAxis_Y1, 0.0, 1.0, ImGuiCond_Always);
          ImPlot::PlotLine("x = mid", profile_u.data(), profile_y.data(), grid_h);
          ImPlot::EndPlot();
        }
      }
      ImGui::End();

      renderer.EndFrame();
    }
  } catch (const std::exception& ex) {
    std::cerr << "[AeroSim] Fatal error: " << ex.what() << '\n';
    return 1;
  }
  return 0;
}
