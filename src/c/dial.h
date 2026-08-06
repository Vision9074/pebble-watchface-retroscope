// Draws the Retroscope dial.

#pragma once

#include <pebble.h>

#include "colorways.h"
#include "widgets.h"

typedef struct {
  const Colorway *cw;
  struct tm *now;
  bool connected;
  const char *top_text;      // inside the capsule, above the pivot
  const char *left_text;     // bottom left
  const char *right_text;    // bottom right
  bool top_highlight;
  bool left_highlight;
  bool right_highlight;
} DialState;

// Call on window load and whenever bounds change.
void dial_layout(GRect bounds);

void dial_draw(GContext *ctx, GRect bounds, const DialState *state);
