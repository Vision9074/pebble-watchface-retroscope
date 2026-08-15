// Renders the Retroscope dial.
//
// Drawn entirely from primitives; the project ships no image or font resources.
// The Xeric mark is not drawn - a complication occupies its place. See NOTICE.
//
// Every curve on the face - capsule outline, guilloche, minute track, jump hour
// aperture - is a stadium or circle about one of two centres on the vertical
// axis.
//
// The hand pivots below the upper centre, not on it, so the distance from pivot
// to track varies as it sweeps: shortest at the flanks, longest at the top.
// Tick endpoints are found once in dial_layout by intersecting each minute's
// ray with the two stadium curves, then cached.

#include "dial.h"

// Design units are 200x228, exactly Emery. Scaled by the tighter axis to keep
// proportions on other screens.
#define U_W 200
#define U_H 228

// Proportions measured off product photographs, enlarged by a uniform 1.1 to
// fill a screen taller than the square original.
#define U_CX 100
#define U_TOP_Y 96          // upper centre: capsule top, guilloche, minute track
#define U_BOT_Y 165         // lower centre: capsule bottom and the aperture
#define U_PIVOT_Y 111
#define U_E (U_PIVOT_Y - U_TOP_Y)

#define U_CAPS_OUT 46
#define U_CAPS_IN 39
#define U_TICK_IN 57
#define U_TICK_OUT 70
#define U_AP_RING 27
#define U_AP_WIN 15
#define U_HUB 10
#define U_HAND 73
#define U_TAIL 21
#define U_BT_Y 220
#define U_BT_R 7

// Widest spacing that avoids aliasing; the real guilloche is sub-pixel here.
#define U_GUIL_STEP 3

// Minute 0 at lower left, 60 at lower right. Measured sweep is 240.3 degrees;
// 240 keeps the arithmetic exact at 4 degrees a minute.
#define ANG_START (-120)
#define ANG_PER_MIN 4

// Scale labels, in design units. Not on a common radius - each sits where the
// dial has room. The outer four are held in to keep a two digit box on screen.
static const struct { const char *s; int x, y; } LABELS[] = {
  { "00",  15, 162 }, { "10",  15,  97 }, { "20",  33,  36 },
  { "30", 100,  12 },
  { "40", 167,  36 }, { "50", 185,  97 }, { "60", 185, 162 }
};
#define LABEL_COUNT 7

// Complications use the largest size that fits their slot. All slots start at
// 24; 28 fouls the capsule shoulder and overpowers the dial.
#define SLOT_FONT_COUNT 4
static const char *SLOT_FONT_KEYS[SLOT_FONT_COUNT] = {
  FONT_KEY_GOTHIC_28_BOLD,
  FONT_KEY_GOTHIC_24_BOLD,
  FONT_KEY_GOTHIC_18_BOLD,
  FONT_KEY_GOTHIC_14_BOLD
};

static struct {
  int ox, oy;                    // centring offset on screens that are not 200x228
  GPoint pivot, top_c, bot_c;
  int caps_out, caps_in;
  int ap_ring, ap_win, hub, hand, tail;
  int guil_first, guil_step;
  GPoint bt_c;
  int bt_r;

  GPoint tick_in[61], tick_out[61];
  GPoint label[LABEL_COUNT];

  GPoint top_slot, left_slot, right_slot;
  int top_w, bot_w;

  int hand_w, tick_major_w;
  int label_h, hour_h;
  int slot_from;                 // first usable rung of SLOT_FONT_KEYS

  GFont label_font, hour_font;
  GFont slot_fonts[SLOT_FONT_COUNT];
} L;

static int scale_unit(int v, GRect bounds) {
  const int by_w = v * bounds.size.w / U_W;
  const int by_h = v * bounds.size.h / U_H;
  return by_w < by_h ? by_w : by_h;
}

// graphics_context_set_stroke_width honours only odd widths - an even value is
// stored but drawn one pixel narrower. Scaled widths are rounded up to the next
// odd number so they never collapse into the width below.
static int odd_width(int w, int min) {
  if (w < min)
    w = min;
  return (w & 1) ? w : w + 1;
}

static int isqrt(int v) {
  if (v <= 0)
    return 0;
  int x = v;
  int y = (x + 1) / 2;
  while (y < x) {
    x = y;
    y = (x + v / x) / 2;
  }
  return x;
}

// Distance from the pivot to the stadium of radius r along `angle`.
//
// Flanks are vertical at CX +/- r; the upper cap is an arc of radius r about
// the upper centre, `e` above the pivot. A ray hits one or the other - never
// the lower cap, since the scale stops 60 degrees short of straight down.
static int stadium_hit(int r, int e, int32_t angle) {
  const int32_t s = sin_lookup(angle);
  const int32_t c = cos_lookup(angle);
  const int32_t as = s < 0 ? -s : s;

  if (as > TRIG_MAX_RATIO / 8) {
    const int t = (r * TRIG_MAX_RATIO) / as;
    // Flank hit, provided the crossing is at or below the cap's centre.
    if ((int64_t)t * c <= (int64_t)e * TRIG_MAX_RATIO)
      return t;
  }

  // Cap: |P + t.d - T| = r with P - T = (0, e), so
  // t^2 - 2.e.cos.t + e^2 - r^2 = 0.
  const int ec = (int)(((int64_t)e * c) / TRIG_MAX_RATIO);
  return ec + isqrt(ec * ec - e * e + r * r);
}

static int32_t minute_angle(int minute) {
  return DEG_TO_TRIGANGLE(ANG_START + ANG_PER_MIN * minute);
}

static GPoint polar(int32_t angle, int radius) {
  return GPoint(L.pivot.x + radius * sin_lookup(angle) / TRIG_MAX_RATIO,
                L.pivot.y - radius * cos_lookup(angle) / TRIG_MAX_RATIO);
}

void dial_layout(GRect bounds) {
  L.ox = (bounds.size.w - scale_unit(U_W, bounds)) / 2;
  L.oy = (bounds.size.h - scale_unit(U_H, bounds)) / 2;

  const int cx = L.ox + scale_unit(U_CX, bounds);
  L.pivot = GPoint(cx, L.oy + scale_unit(U_PIVOT_Y, bounds));
  L.top_c = GPoint(cx, L.oy + scale_unit(U_TOP_Y, bounds));
  L.bot_c = GPoint(cx, L.oy + scale_unit(U_BOT_Y, bounds));

  L.caps_out = scale_unit(U_CAPS_OUT, bounds);
  L.caps_in = scale_unit(U_CAPS_IN, bounds);
  L.ap_ring = scale_unit(U_AP_RING, bounds);
  L.ap_win = scale_unit(U_AP_WIN, bounds);
  L.hub = scale_unit(U_HUB, bounds);
  L.hand = scale_unit(U_HAND, bounds);
  L.tail = scale_unit(U_TAIL, bounds);

  // Below three pixels the nested outlines alias into a flat block rather than
  // reading as texture, so the spacing opens up rather than scaling down.
  L.guil_step = scale_unit(U_GUIL_STEP, bounds);
  if (L.guil_step < 3)
    L.guil_step = 3;
  L.guil_first = L.caps_in - L.guil_step;

  L.hand_w = odd_width(scale_unit(5, bounds), 3);
  L.tick_major_w = odd_width(scale_unit(3, bounds), 3);

  L.bt_c = GPoint(cx, L.oy + scale_unit(U_BT_Y, bounds));
  L.bt_r = scale_unit(U_BT_R, bounds);

  // Cache both ends of all 61 ticks; only their colours change between redraws.
  const int e = L.pivot.y - L.top_c.y;
  const int r_in = scale_unit(U_TICK_IN, bounds);
  const int r_out = scale_unit(U_TICK_OUT, bounds);
  for (int m = 0; m <= 60; m++) {
    const int32_t a = minute_angle(m);
    L.tick_in[m] = polar(a, stadium_hit(r_in, e, a));
    L.tick_out[m] = polar(a, stadium_hit(r_out, e, a));
  }

  for (int i = 0; i < LABEL_COUNT; i++)
    L.label[i] = GPoint(L.ox + scale_unit(LABELS[i].x, bounds),
                        L.oy + scale_unit(LABELS[i].y, bounds));

  // Complication slots: the maker's mark position inside the capsule, and the
  // two bottom corners, which the hand never reaches.
  L.top_slot = GPoint(cx, L.oy + scale_unit(82, bounds));
  L.left_slot = GPoint(L.ox + scale_unit(30, bounds), L.oy + scale_unit(202, bounds));
  L.right_slot = GPoint(L.ox + scale_unit(170, bounds), L.oy + scale_unit(202, bounds));
  L.top_w = scale_unit(68, bounds);
  L.bot_w = scale_unit(56, bounds);

  // Type does not scale with the dial, so a shrunken dial drops a rung. On
  // Emery 24 is the largest scale size clearing the screen edge and its own
  // ticks; the 144 px screens draw at 0.72, where 18 is the equivalent.
  const bool small = scale_unit(U_W, bounds) * 10 < U_W * 9;
  L.label_h = small ? 18 : 24;
  L.hour_h = small ? 18 : 28;
  L.slot_from = small ? 2 : 1;
  L.label_font = fonts_get_system_font(
      small ? FONT_KEY_GOTHIC_18_BOLD : FONT_KEY_GOTHIC_24_BOLD);
  L.hour_font = fonts_get_system_font(
      small ? FONT_KEY_GOTHIC_18_BOLD : FONT_KEY_GOTHIC_28_BOLD);

  for (int i = 0; i < SLOT_FONT_COUNT; i++)
    L.slot_fonts[i] = fonts_get_system_font(SLOT_FONT_KEYS[i]);
}

static GColor hex(uint32_t rgb) {
  return GColorFromHEX(rgb);
}

// Centres text on its ink rather than its box.
//
// Pebble draws from the top of a box sized to the font's line height, and digit
// ink sits low in that box. The SDK exposes no cap metrics; height/8 is an
// empirical correction, accurate to within a pixel at the sizes used here.
static void text_centered(GContext *ctx, const char *s, GFont font,
                          GPoint center, int width, int height) {
  const GRect box = GRect(center.x - width / 2,
                          center.y - height / 2 - 2 - height / 8,
                          width, height + 4);
  graphics_draw_text(ctx, s, font, box, GTextOverflowModeTrailingEllipsis,
                     GTextAlignmentCenter, NULL);
}

// One capsule outline: a round rect about the segment joining the two centres.
static void stadium(GContext *ctx, int r) {
  graphics_draw_round_rect(ctx,
      GRect(L.top_c.x - r, L.top_c.y - r, r * 2, (L.bot_c.y - L.top_c.y) + r * 2), r);
}

// Draws a reading at the largest size that fits its slot.
static void draw_widget(GContext *ctx, const char *s, GColor color,
                        GPoint slot, int width, int from) {
  if (!s || s[0] == '\0')
    return;

  graphics_context_set_text_color(ctx, color);

  for (int i = from; i < SLOT_FONT_COUNT; i++) {
    const GSize size = graphics_text_layout_get_content_size(
        s, L.slot_fonts[i], GRect(0, 0, 200, 60),
        GTextOverflowModeTrailingEllipsis, GTextAlignmentCenter);

    // Smallest size is used whether it fits or not.
    if (size.w <= width || i == SLOT_FONT_COUNT - 1) {
      text_centered(ctx, s, L.slot_fonts[i], slot, width + 16, size.h);
      return;
    }
  }
}

void dial_draw(GContext *ctx, GRect bounds, const DialState *st) {
  Colorway mono;
  const Colorway *cw = colorway_resolve(st->cw, &mono);
  const int minutes = st->now->tm_min;

  graphics_context_set_antialiased(ctx, true);

  // Dial bleeds to the screen border; no case edge is drawn.
  graphics_context_set_fill_color(ctx, hex(cw->dial));
  graphics_fill_rect(ctx, bounds, 0, GCornerNone);

#if defined(PBL_COLOR)
  // Guilloche is a mid tone against the dial. Black and white has none, so it
  // is omitted rather than drawn as stripes.
  graphics_context_set_stroke_width(ctx, 1);
  graphics_context_set_stroke_color(ctx, hex(cw->guilloche));
  for (int r = L.guil_first; r > L.guil_step; r -= L.guil_step)
    stadium(ctx, r);
#endif

  // Two passes a pixel apart; draw_round_rect ignores stroke width.
  graphics_context_set_stroke_width(ctx, 1);
  graphics_context_set_stroke_color(ctx, hex(cw->caps_out));
  stadium(ctx, L.caps_out);
  stadium(ctx, L.caps_out - 1);
  graphics_context_set_stroke_color(ctx, hex(cw->caps_in));
  stadium(ctx, L.caps_in);
  stadium(ctx, L.caps_in - 1);

  // Minute track; every fifth tick is heavier, and on some dials a different
  // colour.
  for (int m = 0; m <= 60; m++) {
    const bool major = (m % 5) == 0;
    graphics_context_set_stroke_color(ctx, hex(major ? cw->tick_major : cw->tick_minor));
    graphics_context_set_stroke_width(ctx, major ? L.tick_major_w : 1);
    graphics_draw_line(ctx, L.tick_in[m], L.tick_out[m]);
  }

  graphics_context_set_text_color(ctx, hex(cw->numeral));
  for (int i = 0; i < LABEL_COUNT; i++)
    text_centered(ctx, LABELS[i].s, L.label_font, L.label[i], 44, L.label_h);

  // Jump hour, in a countersunk port on the capsule's lower centre.
  char hour[4];
  if (clock_is_24h_style()) {
    snprintf(hour, sizeof(hour), "%02d", st->now->tm_hour);
  } else {
    int h = st->now->tm_hour % 12;
    if (h == 0)
      h = 12;
    snprintf(hour, sizeof(hour), "%d", h);
  }
  graphics_context_set_fill_color(ctx, hex(cw->ap_ring));
  graphics_fill_circle(ctx, L.bot_c, L.ap_ring);
  // Rim stands in for the chamfer's shadow; without it the port reads flat.
  graphics_context_set_fill_color(ctx, hex(cw->caps_out));
  graphics_fill_circle(ctx, L.bot_c, L.ap_win + 2);
  graphics_context_set_fill_color(ctx, hex(cw->disc));
  graphics_fill_circle(ctx, L.bot_c, L.ap_win);
  graphics_context_set_text_color(ctx, hex(cw->disc_text));
  text_centered(ctx, hour, L.hour_font, L.bot_c, L.ap_win * 2 + 8, L.hour_h);

  draw_widget(ctx, st->left_text,
              st->left_highlight ? hex(cw->hand) : hex(cw->info),
              L.left_slot, L.bot_w, L.slot_from);
  draw_widget(ctx, st->right_text,
              st->right_highlight ? hex(cw->hand) : hex(cw->info),
              L.right_slot, L.bot_w, L.slot_from);

  if (!st->connected) {
    graphics_context_set_fill_color(ctx, hex(cw->info));
    graphics_fill_circle(ctx, L.bt_c, L.bt_r);
    graphics_context_set_fill_color(ctx, hex(cw->dial));
    graphics_fill_circle(ctx, L.bt_c, L.bt_r - 2);
    const int d = (L.bt_r * 62) / 100;
    graphics_context_set_stroke_color(ctx, hex(cw->info));
    graphics_context_set_stroke_width(ctx, 3);
    graphics_draw_line(ctx,
        GPoint(L.bt_c.x - d, L.bt_c.y - d), GPoint(L.bt_c.x + d, L.bt_c.y + d));
  }

  // Retrograde hand: parallel baton with a short counterweight, no taper. Its
  // fixed length overshoots the ticks at the flanks and just meets them at the
  // top, as on the watch.
  const int32_t angle = minute_angle(minutes);
  graphics_context_set_stroke_color(ctx, hex(cw->hand));
  graphics_context_set_stroke_width(ctx, L.hand_w);
  graphics_draw_line(ctx, polar(angle + TRIG_MAX_ANGLE / 2, L.tail),
                          polar(angle, L.hand));
  graphics_context_set_fill_color(ctx, hex(cw->hub));
  graphics_fill_circle(ctx, L.pivot, L.hub);

  // Drawn last: the hand sweeps over this slot and must not obscure it.
  draw_widget(ctx, st->top_text,
              st->top_highlight ? hex(cw->hand) : hex(cw->info),
              L.top_slot, L.top_w, L.slot_from);
}
