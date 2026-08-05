// Palettes modelled on the Xeric Retroscope Jump Hour Retrograde range.
//
// The names identify which Xeric model each palette is drawn from, so wearers
// can recognise the dial they are choosing. The colour values were sampled off
// the product photographs and quantised to the Pebble display; they approximate
// the real watches rather than reproducing any Xeric specification. See NOTICE.
//
// Colours are written as 0xRRGGBB with every channel restricted to
// 00/55/AA/FF, which is exactly the Pebble 64-colour display's gamut, so
// GColorFromHEX maps them without dithering.

#pragma once

#include <pebble.h>

typedef struct {
  const char *id;
  uint32_t dial;         // the whole face; it bleeds to the screen edge
  uint32_t guilloche;    // the fine nested lines inside the capsule
  uint32_t caps_out;     // outer capsule outline
  uint32_t caps_in;      // inner capsule outline
  uint32_t tick_major;   // every fifth minute, drawn heavier
  uint32_t tick_minor;   // the other minutes
  uint32_t numeral;      // the 00..60 scale labels
  uint32_t ap_ring;      // steel surround of the jump hour aperture
  uint32_t disc;         // the hour disc showing through it
  uint32_t disc_text;    // the hour itself
  uint32_t hand;         // retrograde minute hand
  uint32_t hub;          // its cap at the pivot
  uint32_t info;         // complications
} Colorway;

#define COLORWAY_COUNT 8

// The dial a fresh install gets, and where an unrecognised id lands.
#define COLORWAY_DEFAULT "silver"

// Held in alphabetical order by display name, matching the settings page.
extern const Colorway COLORWAYS[COLORWAY_COUNT];

// Falls back to COLORWAY_DEFAULT for an unknown id rather than failing.
const Colorway *colorway_find(const char *id);
