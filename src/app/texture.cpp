#include "texture.hpp"

#include <format>
#include <SDL3/SDL.h>


void SDLTextureDeleter::operator()(SDL_Texture* texture) const {
  SDL_DestroyTexture(texture);
}

std::expected<Texture, std::string> CreateTexture(SDL_Renderer* renderer, int width, int height, SDL_PixelFormat pixel_format) {
  SDL_Texture* texture = SDL_CreateTexture(renderer, pixel_format, SDL_TEXTUREACCESS_STREAMING, width, height);
  if (!texture) {
    return std::unexpected{std::format("Failed to create texture: {}", SDL_GetError())};
  }
  return Texture{texture};
}

std::expected<Texture, std::string> CreateRenderTarget(SDL_Renderer* renderer, int width, int height, SDL_PixelFormat pixel_format) {
  SDL_Texture* texture = SDL_CreateTexture(renderer, pixel_format, SDL_TEXTUREACCESS_TARGET, width, height);
  if (!texture) {
    return std::unexpected{std::format("Failed to create render target texture: {}", SDL_GetError())};
  }
  return Texture{texture};
}
