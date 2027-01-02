#pragma once

#include <expected>
#include <memory>
#include <string>
#include <SDL3/SDL_pixels.h>


struct SDL_Texture;
struct SDL_Renderer;

struct SDLTextureDeleter {
  void operator()(SDL_Texture* texture) const;
};

using Texture = std::unique_ptr<SDL_Texture, SDLTextureDeleter>;

constexpr SDL_PixelFormat kTextureDefaultPixelFormat = SDL_PIXELFORMAT_RGBA8888;

std::expected<Texture, std::string> CreateTexture(SDL_Renderer* renderer, int width, int height, SDL_PixelFormat pixel_format = kTextureDefaultPixelFormat);
std::expected<Texture, std::string> CreateRenderTarget(SDL_Renderer* renderer, int width, int height, SDL_PixelFormat pixel_format = kTextureDefaultPixelFormat);
