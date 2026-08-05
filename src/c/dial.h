// Draws the Retroscope dial.

#pragma once

#include <pebble.h>

#include "colorways.h"
#include "widgets.h"

typedef struct {
  const Colorway *cw;
  struct tm *now;
  bool connected;
  const char *top_text;      // the slot where the maker's mark sits
  const char *left_text;     // bottom left, outside the capsule
  const char *right_text;    // bottom right
  bool top_highlight;
  bool left_highlight;
  bool right_highlight;
} DialState;

// Computes the layout for the given bounds. Call once on window load and again
// only if the bounds change.
void dial_layout(GRect bounds);

void dial_draw(GContext *ctx, GRect bounds, const DialState *state);
