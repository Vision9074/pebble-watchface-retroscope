// Palettes modelled on the Xeric Retroscope Jump Hour Retrograde range.
//
// Names identify the Xeric model each palette is drawn from. Values were
// sampled off product photographs and quantised to the Pebble display; they
// approximate the real watches rather than reproducing any Xeric
// specification. See NOTICE.
//
// Channels are restricted to 00/55/AA/FF, the Pebble 64-colour gamut, so
// GColorFromHEX maps them without dithering.

#pragma once

#include <pebble.h>

typedef struct {
  const char *id;
  uint32_t dial;         // whole face; bleeds to the screen edge
  uint32_t guilloche;    // nested lines inside the capsule
  uint32_t caps_out;     // outer capsule outline
  uint32_t caps_in;      // inner capsule outline
  uint32_t tick_major;   // every fifth minute, drawn heavier
  uint32_t tick_minor;   // the other minutes
  uint32_t numeral;      // 00..60 scale labels
  uint32_t ap_ring;      // steel surround of the jump hour aperture
  uint32_t disc;         // hour disc showing through it
  uint32_t disc_text;    // the hour itself
  uint32_t hand;         // retrograde minute hand
  uint32_t hub;          // its cap at the pivot
  uint32_t info;         // complications
} Colorway;

#define COLORWAY_COUNT 8

#define COLORWAY_DEFAULT "silver"

extern const Colorway COLORWAYS[COLORWAY_COUNT];

// Returns COLORWAY_DEFAULT for an unknown id.
const Colorway *colorway_find(const char *id);

// On colour screens this is the palette unchanged. On black and white it is
// collapsed to two tones, keyed off the dial's own lightness so a dark colorway
// stays dark. Writes through `out` and returns it.
const Colorway *colorway_resolve(const Colorway *cw, Colorway *out);
