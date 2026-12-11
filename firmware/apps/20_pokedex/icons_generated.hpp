#pragma once

// 由 tools/build_icons.py 自动生成，请勿手工编辑。
// 透明像素使用 sprite.hpp 的 pokedex::kTransparentKey。
#include <stdint.h>

namespace pokedex {
namespace data {

struct Icon {
  uint16_t width;
  uint16_t height;
  const uint16_t* palette;
  const uint8_t* indices;

  uint16_t pixel(uint32_t index) const {
    const uint8_t packed = indices[index >> 1];
    return palette[(index & 1) ? (packed & 0x0F) : (packed >> 4)];
  }
};

extern const Icon kPokemonIcons[649];
extern const Icon kPokeBallIcon;

}  // namespace data
}  // namespace pokedex
