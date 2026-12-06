#include "FieldTexture.h"

#include <cassert>
#include <utility>

namespace aerosim::viz {

FieldTexture::FieldTexture() {
  glGenTextures(1, &texture_id_);
  glBindTexture(GL_TEXTURE_2D, texture_id_);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

FieldTexture::~FieldTexture() {
  if (texture_id_ != 0) {
    glDeleteTextures(1, &texture_id_);
  }
}

FieldTexture::FieldTexture(FieldTexture&& other) noexcept
    : texture_id_(std::exchange(other.texture_id_, 0)),
      width_(std::exchange(other.width_, 0)),
      height_(std::exchange(other.height_, 0)) {}

FieldTexture& FieldTexture::operator=(FieldTexture&& other) noexcept {
  if (this != &other) {
    if (texture_id_ != 0) {
      glDeleteTextures(1, &texture_id_);
    }
    texture_id_ = std::exchange(other.texture_id_, 0);
    width_ = std::exchange(other.width_, 0);
    height_ = std::exchange(other.height_, 0);
  }
  return *this;
}

void FieldTexture::Upload(int width, int height, std::span<const float> data) {
  assert(width > 0 && height > 0);
  assert(data.size() == static_cast<size_t>(width) * static_cast<size_t>(height));

  glBindTexture(GL_TEXTURE_2D, texture_id_);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

  if (width != width_ || height != height_) {
    width_ = width;
    height_ = height;
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R32F, width_, height_, 0, GL_RED, GL_FLOAT, data.data());
  } else {
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width_, height_, GL_RED, GL_FLOAT, data.data());
  }
}

void FieldTexture::Bind(GLuint unit) const {
  glActiveTexture(GL_TEXTURE0 + unit);
  glBindTexture(GL_TEXTURE_2D, texture_id_);
}

} // namespace aerosim::viz
