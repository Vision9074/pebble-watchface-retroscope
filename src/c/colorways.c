#include "colorways.h"

#include <string.h>

// Colorways ordered alphabetically to match settings page.
const Colorway COLORWAYS[COLORWAY_COUNT] = {
  { .id = "blackorange",                             // Black Orange
    .dial = 0x000000, .guilloche = 0x555555,
    .caps_out = 0xFF5500, .caps_in = 0xFFFFFF,
    .tick_major = 0xFF5500, .tick_minor = 0xFFFFFF, .numeral = 0xFF5500,
    .ap_ring = 0xAAAAAA, .disc = 0x000000, .disc_text = 0xFFFFFF,
    .hand = 0xFFFFFF, .hub = 0xFFFFFF, .info = 0xFF5500 },

  // Hour disc reversed out: black disc, dial-coloured numeral.
  { .id = "caution",                                 // Caution Yellow
    .dial = 0xFFAA00, .guilloche = 0xAA5500,
    .caps_out = 0x000000, .caps_in = 0x000000,
    .tick_major = 0x000000, .tick_minor = 0x000000, .numeral = 0x000000,
    .ap_ring = 0xAAAAAA, .disc = 0x000000, .disc_text = 0xFFAA00,
    .hand = 0xFF0000, .hub = 0x000000, .info = 0x000000 },

  // Accent on the minute ticks; fifth-minute ticks match the numerals.
  { .id = "mintruby",                                // Mint Ruby
    .dial = 0xAAFFAA, .guilloche = 0x55FF55,
    .caps_out = 0x005500, .caps_in = 0x005500,
    .tick_major = 0x005500, .tick_minor = 0xAA0055, .numeral = 0x005500,
    .ap_ring = 0xAAAAAA, .disc = 0xAAFFAA, .disc_text = 0x005500,
    .hand = 0xAA0055, .hub = 0xAAFFAA, .info = 0x005500 },

  // Seafoam accent on fifth-minute ticks, capsule outline, hand and hour.
  { .id = "navy",                                    // Navy
    .dial = 0x0000AA, .guilloche = 0x0055AA,
    .caps_out = 0x55FFAA, .caps_in = 0xFFFFFF,
    .tick_major = 0x55FFAA, .tick_minor = 0xFFFFFF, .numeral = 0xFFFFFF,
    .ap_ring = 0xAAAAAA, .disc = 0x000055, .disc_text = 0x55FFAA,
    .hand = 0x55FFAA, .hub = 0x5555AA, .info = 0xFFFFFF },

  // Dial measures teal-cast green, not bottle green.
  { .id = "racing",                                  // Racing Green
    .dial = 0x005555, .guilloche = 0x005500,
    .caps_out = 0xFFFFFF, .caps_in = 0xFFFFFF,
    .tick_major = 0xFFFFFF, .tick_minor = 0xFFFFFF, .numeral = 0xFFFFFF,
    .ap_ring = 0xAAAAAA, .disc = 0xFFFFFF, .disc_text = 0x005555,
    .hand = 0xFFFF00, .hub = 0x005500, .info = 0xFFFFFF },

  // Hub a shade darker than the dial; on the watch it reads only by shadow.
  { .id = "red",                                     // Red
    .dial = 0xFF0000, .guilloche = 0xAA0000,
    .caps_out = 0xFFFFFF, .caps_in = 0xFFFFFF,
    .tick_major = 0xFFFFFF, .tick_minor = 0xFFFFFF, .numeral = 0xFFFFFF,
    .ap_ring = 0xFFFFFF, .disc = 0xFF0000, .disc_text = 0xFFFFFF,
    .hand = 0xFFFFFF, .hub = 0xAA0000, .info = 0xFFFFFF },

  // Covers Silver Blue and Silver Black; same dial, different strap.
  // Brushed grey dial rendered white to hold contrast against black markings.
  { .id = "silver",                                  // Silver
    .dial = 0xFFFFFF, .guilloche = 0xAAAAAA,
    .caps_out = 0x000000, .caps_in = 0x000000,
    .tick_major = 0x000000, .tick_minor = 0x000000, .numeral = 0x000000,
    .ap_ring = 0xAAAAAA, .disc = 0xFFFFFF, .disc_text = 0x000000,
    .hand = 0xFF5500, .hub = 0x000000, .info = 0x000000 },

  { .id = "slate",                                   // Slate Blue
    .dial = 0x00AAFF, .guilloche = 0x0055AA,
    .caps_out = 0x000000, .caps_in = 0x000000,
    .tick_major = 0x000000, .tick_minor = 0x000000, .numeral = 0x000000,
    .ap_ring = 0xAAAAAA, .disc = 0x00AAFF, .disc_text = 0x000000,
    .hand = 0xFFFFFF, .hub = 0x000000, .info = 0x000000 }
};

#if defined(PBL_BW)
static bool dial_is_dark(uint32_t rgb) {
  const int r = (rgb >> 16) & 0xFF;
  const int g = (rgb >> 8) & 0xFF;
  const int b = rgb & 0xFF;
  return (r * 30 + g * 59 + b * 11) / 100 < 128;
}
#endif

const Colorway *colorway_resolve(const Colorway *cw, Colorway *out) {
#if defined(PBL_BW)
  // One bit per pixel leaves no mid tones, so every marking goes to full
  // contrast against a dial that is simply black or white. The guilloche and
  // the steel aperture ring have no equivalent and are handled in dial.c.
  const uint32_t bg = dial_is_dark(cw->dial) ? 0x000000 : 0xFFFFFF;
  const uint32_t fg = dial_is_dark(cw->dial) ? 0xFFFFFF : 0x000000;

  out->id = cw->id;
  out->dial = bg;
  out->guilloche = bg;
  out->caps_out = fg;
  out->caps_in = fg;
  out->tick_major = fg;
  out->tick_minor = fg;
  out->numeral = fg;
  out->ap_ring = fg;
  out->disc = bg;
  out->disc_text = fg;
  out->hand = fg;
  out->hub = fg;
  out->info = fg;
  return out;
#else
  (void)out;
  return cw;
#endif
}

const Colorway *colorway_find(const char *id) {
  if (id) {
    for (int i = 0; i < COLORWAY_COUNT; i++) {
      if (strcmp(COLORWAYS[i].id, id) == 0)
        return &COLORWAYS[i];
    }
  }

  // Unknown id falls back to the default colorway.
  for (int i = 0; i < COLORWAY_COUNT; i++) {
    if (strcmp(COLORWAYS[i].id, COLORWAY_DEFAULT) == 0)
      return &COLORWAYS[i];
  }
  return &COLORWAYS[0];
}
