#include "colorways.h"

#include <string.h>

// Three of these dials give the fifth-minute ticks a different colour from the
// minute ticks - it is the range's one real graphic flourish, and the capsule's
// outer line follows the major ticks where that happens. The other five draw
// the whole scale in one colour, so major and minor are simply set alike.
// Alphabetical by display name, so this table reads in the same order as the
// settings page. Nothing here depends on the position, which is why the
// fallback below looks Silver up by id rather than taking the first entry.
const Colorway COLORWAYS[COLORWAY_COUNT] = {
  { .id = "blackorange",                             // Black Orange
    .dial = 0x000000, .guilloche = 0x555555,
    .caps_out = 0xFF5500, .caps_in = 0xFFFFFF,
    .tick_major = 0xFF5500, .tick_minor = 0xFFFFFF, .numeral = 0xFF5500,
    .ap_ring = 0xAAAAAA, .disc = 0x000000, .disc_text = 0xFFFFFF,
    .hand = 0xFFFFFF, .hub = 0xFFFFFF, .info = 0xFF5500 },

  { .id = "caution",                                 // Caution Yellow
    .dial = 0xFFAA00, .guilloche = 0xAA5500,
    .caps_out = 0x000000, .caps_in = 0x000000,
    .tick_major = 0x000000, .tick_minor = 0x000000, .numeral = 0x000000,
    // The one dial whose hour disc is reversed out: a black disc carrying the
    // dial's own yellow, rather than the dial colour carrying the markings.
    .ap_ring = 0xAAAAAA, .disc = 0x000000, .disc_text = 0xFFAA00,
    .hand = 0xFF0000, .hub = 0x000000, .info = 0x000000 },

  // Mint Ruby inverts the trick Navy plays: here it is the minute ticks that
  // take the accent and the fifth-minute ticks that stay with the numerals.
  { .id = "mintruby",                                // Mint Ruby
    .dial = 0xAAFFAA, .guilloche = 0x55FF55,
    .caps_out = 0x005500, .caps_in = 0x005500,
    .tick_major = 0x005500, .tick_minor = 0xAA0055, .numeral = 0x005500,
    .ap_ring = 0xAAAAAA, .disc = 0xAAFFAA, .disc_text = 0x005500,
    .hand = 0xAA0055, .hub = 0xAAFFAA, .info = 0x005500 },

  // Navy carries a seafoam accent: major ticks, capsule outer line, hand and
  // the hour numeral all take it, against white minute ticks and numerals.
  { .id = "navy",                                    // Navy
    .dial = 0x0000AA, .guilloche = 0x0055AA,
    .caps_out = 0x55FFAA, .caps_in = 0xFFFFFF,
    .tick_major = 0x55FFAA, .tick_minor = 0xFFFFFF, .numeral = 0xFFFFFF,
    .ap_ring = 0xAAAAAA, .disc = 0x000055, .disc_text = 0x55FFAA,
    .hand = 0x55FFAA, .hub = 0x5555AA, .info = 0xFFFFFF },

  // Racing Green. Measured, the dial is a green with a distinct teal cast
  // rather than a pure bottle green, so it is left where the samples put it.
  { .id = "racing",                                  // Racing Green
    .dial = 0x005555, .guilloche = 0x005500,
    .caps_out = 0xFFFFFF, .caps_in = 0xFFFFFF,
    .tick_major = 0xFFFFFF, .tick_minor = 0xFFFFFF, .numeral = 0xFFFFFF,
    .ap_ring = 0xAAAAAA, .disc = 0xFFFFFF, .disc_text = 0x005555,
    .hand = 0xFFFF00, .hub = 0x005500, .info = 0xFFFFFF },

  { .id = "red",                                     // Red
    .dial = 0xFF0000, .guilloche = 0xAA0000,
    .caps_out = 0xFFFFFF, .caps_in = 0xFFFFFF,
    .tick_major = 0xFFFFFF, .tick_minor = 0xFFFFFF, .numeral = 0xFFFFFF,
    .ap_ring = 0xFFFFFF, .disc = 0xFF0000, .disc_text = 0xFFFFFF,
    // The hub is red on the real watch and shows only by its shadow. Dropped a
    // shade here so it still reads as the anchor the hand turns on.
    .hand = 0xFFFFFF, .hub = 0xAA0000, .info = 0xFFFFFF },

  // Silver. One dial, sold on two straps as Silver Blue and Silver Black; the
  // face is identical on both, so they are one colourway here.
  //
  // The real dial is a brushed mid grey. It is kept white for the same reason
  // the Timeline face keeps its silver dial white: at 0xAAAAAA the black
  // markings lose their contrast on the wrist even though they survive in the
  // emulator, and every marking on this dial is black.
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

const Colorway *colorway_find(const char *id) {
  if (id) {
    for (int i = 0; i < COLORWAY_COUNT; i++) {
      if (strcmp(COLORWAYS[i].id, id) == 0)
        return &COLORWAYS[i];
    }
  }

  // An unrecognised id lands on the same dial a fresh install gets, rather than
  // on whichever one happens to sort first.
  for (int i = 0; i < COLORWAY_COUNT; i++) {
    if (strcmp(COLORWAYS[i].id, COLORWAY_DEFAULT) == 0)
      return &COLORWAYS[i];
  }
  return &COLORWAYS[0];
}
