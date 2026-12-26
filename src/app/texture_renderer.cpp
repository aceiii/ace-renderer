#include "texture_renderer.hpp"

#include <SDL3/SDL.h>


struct TextureRenderer::Context {
  uint32_t* pixels;
  int pitch;
  int stride;
};

TextureRenderer::TextureRenderer(Texture&& texture) : texture_{std::move(texture)} {
}

TextureRenderer::~TextureRenderer() {
}

void TextureRenderer::BeginDrawing(TextureRenderer::DrawingCallback callback) {
  Lock();
  callback(*this, texture_->w, texture_->h);
  Unlock();
}

void TextureRenderer::Lock() {
  if (context_) {
    return;
  }

  void* raw_pixels;
  int pitch;
  if (SDL_LockTexture(texture_.get(), nullptr, &raw_pixels, &pitch)) {
    context_ = std::make_unique<Context>();
    context_->pixels = static_cast<uint32_t*>(raw_pixels);
    context_->stride = pitch / sizeof(uint32_t);
    context_->pitch = pitch;
  }
}

void TextureRenderer::Unlock() {
  if (!context_) {
    return;
  }

  SDL_UnlockTexture(texture_.get());
  context_ = nullptr;
}

int TextureRenderer::GetWidth() const {
  return texture_->w;
}

int TextureRenderer::GetHeight() const {
  return texture_->h;
}

SDL_Texture* TextureRenderer::GetTexture() const {
  return texture_.get();
}

void TextureRenderer::Fill(uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
  const int width = texture_->w;
  const int height = texture_->h;

  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) {
      context_->pixels[(y * context_->stride) + x] = (r << 24) | (g << 16) | (b << 8) | a;
    }
  }
}

void TextureRenderer::Plot(int x, int y, uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
  context_->pixels[(y * context_->stride) + x] = (r << 24) | (g << 16) | (b << 8) | a;
}
