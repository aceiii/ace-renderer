#pragma once

#include "app/texture.hpp"

#include <functional>
#include <memory>


class TextureRenderer {
public:
  struct Config {
    bool flip_y;
  };

  using DrawingCallback = std::function<void(TextureRenderer& renderer, int width, int height)>;

  TextureRenderer() = delete;
  TextureRenderer(Texture&& texture, Config config);
  ~TextureRenderer();

  void BeginDrawing(DrawingCallback callback);
  void Lock();
  void Unlock();

  int GetWidth() const;
  int GetHeight() const;
  SDL_Texture* GetTexture() const;

  // Drawing functions
  void Fill(uint8_t r, uint8_t g, uint8_t b, uint8_t a);
  void Plot(int x, int y, uint8_t r, uint8_t g, uint8_t b, uint8_t a);

private:
  struct Context;
  std::unique_ptr<Context> context_;

  Texture texture_;
  Config config_;
};
