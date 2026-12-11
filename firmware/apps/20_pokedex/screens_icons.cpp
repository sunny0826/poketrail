#include "screens.hpp"
#include "board.hpp"
#include "icons_generated.hpp"
#include <algorithm>
#include <cstdio>

namespace pokedex { namespace ui {
using namespace adventure;

void Screens::thumbnail(uint16_t id, int x, int y, unsigned scale) {
  if (!id || id > kSpeciesCount || !scale) return;
  const auto& icon = data::kPokemonIcons[id - 1];
  const int left = x - icon.width * int(scale) / 2;
  const int top = y - icon.height * int(scale) / 2;
  if (scale == 1) {
    const auto* palette = reinterpret_cast<const lgfx::rgb565_t*>(icon.palette);
    M5.Display.pushImage(left, top, icon.width, icon.height,
                         icon.indices, 0, lgfx::palette_4bit, palette);
    return;
  }
  const size_t scaledWidth = size_t(icon.width) * scale;
  if (scaledWidth <= sizeof(sceneRow_) / sizeof(sceneRow_[0])) {
    for (unsigned row = 0; row < icon.height; ++row) {
      uint16_t* dst = sceneRow_;
      for (unsigned col = 0; col < icon.width; ++col, dst += scale)
        std::fill_n(dst, scale, icon.pixel(row * icon.width + col));
      for (unsigned dy = 0; dy < scale; ++dy)
        M5.Display.pushImage(left, top + int(row * scale + dy), int(scaledWidth), 1,
                             sceneRow_, kTransparentKey);
    }
    return;
  }
  for (unsigned row = 0; row < icon.height; ++row)
    for (unsigned col = 0; col < icon.width; ++col) {
      const uint16_t color = icon.pixel(row * icon.width + col);
      if (color != kTransparentKey)
        M5.Display.fillRect(left + col * scale, top + row * scale, scale, scale, color);
    }
}

void Screens::captureBadge(const Save& save, int x, int y) {
  const auto& icon = data::kPokeBallIcon;
  const auto* palette = reinterpret_cast<const lgfx::rgb565_t*>(icon.palette);
  M5.Display.pushImage(x - icon.width / 2, y - icon.height / 2, icon.width, icon.height,
                       icon.indices, 0, lgfx::palette_4bit, palette);
  char text[8];
  snprintf(text, sizeof(text), "%u", capturedSpeciesCount(save));
  M5.Display.setTextDatum(middle_left);
  M5.Display.setFont(&fonts::Font2);
  M5.Display.setTextColor(theme::kText);
  M5.Display.drawString(text, x + icon.width / 2 + 8, y);
}

} }
