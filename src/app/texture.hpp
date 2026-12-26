#pragma once

#include <expected>
#include <memory>
#include <string>


struct SDL_Texture;
struct SDL_Renderer;

struct SDLTextureDeleter {
  void operator()(SDL_Texture* texture) const;
};

using Texture = std::unique_ptr<SDL_Texture, SDLTextureDeleter>;

std::expected<Texture, std::string>  CreateTexture(SDL_Renderer* renderer, int width, int height);
std::expected<Texture, std::string>  CreateRenderTarget(SDL_Renderer* renderer, int width, int height);
