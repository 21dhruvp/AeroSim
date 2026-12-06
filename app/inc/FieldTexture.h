#pragma once

#include <glad/gl.h>
#include <span>

namespace aerosim::viz {

/// Single-channel 32-bit float 2D GPU texture for displaying scalar simulation fields.
class FieldTexture {
public:
  FieldTexture();
  ~FieldTexture();

  FieldTexture(const FieldTexture&) = delete;
  FieldTexture& operator=(const FieldTexture&) = delete;
  FieldTexture(FieldTexture&& other) noexcept;
  FieldTexture& operator=(FieldTexture&& other) noexcept;

  /// Uploads row-major scalar values of size width * height to the GPU texture.
  void Upload(int width, int height, std::span<const float> data);
  void Bind(GLuint unit = 0) const;

  [[nodiscard]] int Width() const noexcept { return width_; }
  [[nodiscard]] int Height() const noexcept { return height_; }

private:
  GLuint texture_id_{0};
  int width_{0};
  int height_{0};
};

} // namespace aerosim::viz
