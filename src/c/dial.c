// Renders the Retroscope dial.
//
// An interpretation of the Xeric Retroscope Jump Hour Retrograde dial, not a
// copy of it: every element here is drawn from primitives, and the project
// ships no image or font resources at all. The Xeric mark is not drawn - a
// wearer-chosen complication occupies its place. See NOTICE.
//
// The whole face is built on two centres a fixed distance apart on the vertical
// axis. Everything with a curve in it - the capsule outline, the guilloche
// inside it, the minute track, the jump hour aperture - is a stadium or a
// circle about one of those two points, which is why the dial reads as one
// nested set of shapes rather than a collection of rings.
//
// The minute hand pivots seven units below the upper centre, which is what
// makes the scale interesting: the track is a stadium but the hand turns about
// a point that is not its centre, so the distance from the pivot out to the
// ticks changes as the hand sweeps. The tick endpoints are worked out once in
// dial_layout by intersecting each minute's ray with the two stadium curves.

#include "dial.h"

// The design is written in 200x228 units, which is exactly Emery, and scaled
// by the tighter axis so a different screen keeps the proportions.
#define U_W 200
#define U_H 228

// Everything is 1.1x the sizes taken straight off the product photographs. The
// dial there is square, this screen is not, and drawn true to scale it left a
// fifteen pixel letterbox top and bottom plus a strip either side of the 10 and
// 50 labels. One uniform 1.1 absorbs both: the scale numerals still fit between
// the screen edge and their own ticks, the 30 sits three pixels off the top the
// way it sits at the top of the real dial, and because it is uniform every
// circle stays a circle and every internal proportion is untouched - the gap
// between the hub and the aperture, for one, is still exactly what it measures
// on the watch.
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

// The real guilloche runs at about a unit and a half between lines. That is
// under a pixel here and would only alias, so it is opened out to the tightest
// spacing 200 pixels can actually hold.
#define U_GUIL_STEP 3

// Zero minutes sits at the lower left and sixty at the lower right, 240 degrees
// apart, so a minute is four degrees. Measured off the dial the sweep is 240.3
// degrees; four degrees a minute is that to within a third of a degree and
// keeps the arithmetic exact.
#define ANG_START (-120)
#define ANG_PER_MIN 4

// Scale labels, in design units. They are not on a common radius - the real
// dial pushes each one out into the space it has, which is why 00 and 60 sit
// lower than the track alone would put them.
//
// 00, 10, 50 and 60 sit a little further in than the 1.1 scale alone would put
// them. At 24 point a two digit box is half as wide again as it was, and out at
// the strict positions it ran off the screen; pulling them in keeps a clear gap
// to the outer end of their own ticks, which is the edge that matters.
static const struct { const char *s; int x, y; } LABELS[] = {
  { "00",  15, 162 }, { "10",  15,  97 }, { "20",  33,  36 },
  { "30", 100,  12 },
  { "40", 167,  36 }, { "50", 185,  97 }, { "60", 185, 162 }
};
#define LABEL_COUNT 7

// Complications take the largest of these that fits their slot, so a short
// reading like "72%" is set as large as a long one like "Wed 24".
//
// Every slot starts at 24 rather than 28. In the bottom two a 28 point box
// runs into the shoulder of the capsule; in the top one it fits, but the mark
// it stands in for is only about fifteen pixels tall and a reading twice that
// size stops looking like part of the dial and starts looking like a label
// dropped on top of it.
#define SLOT_FONT_COUNT 4
static const char *SLOT_FONT_KEYS[SLOT_FONT_COUNT] = {
  FONT_KEY_GOTHIC_28_BOLD,
  FONT_KEY_GOTHIC_24_BOLD,
  FONT_KEY_GOTHIC_18_BOLD,
  FONT_KEY_GOTHIC_14_BOLD
};

static struct {
  int ox, oy;                    // centring offset for a screen that is not 200x228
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

  GFont label_font, hour_font;
  GFont slot_fonts[SLOT_FONT_COUNT];
} L;

static int scale_unit(int v, GRect bounds) {
  const int by_w = v * bounds.size.w / U_W;
  const int by_h = v * bounds.size.h / U_H;
  return by_w < by_h ? by_w : by_h;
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

// How far from the pivot the stadium of radius r sits, along `angle`.
//
// The stadium's flanks are vertical at CX +/- r and its upper cap is an arc of
// radius r about the upper centre, which is `e` above the pivot. A ray leaving
// the pivot meets one or the other; it never reaches the lower cap, because the
// scale stops 60 degrees short of straight down.
static int stadium_hit(int r, int e, int32_t angle) {
  const int32_t s = sin_lookup(angle);
  const int32_t c = cos_lookup(angle);
  const int32_t as = s < 0 ? -s : s;

  if (as > TRIG_MAX_RATIO / 8) {
    const int t = (r * TRIG_MAX_RATIO) / as;
    // The flank is the answer as long as the crossing is at or below the centre
    // the cap is struck from; above that the ray has left the straight part.
    if ((int64_t)t * c <= (int64_t)e * TRIG_MAX_RATIO)
      return t;
  }

  // Cap: |P + t.d - T| = r, and P - T is (0, e), so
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

  L.guil_first = L.caps_in - scale_unit(U_GUIL_STEP, bounds);
  L.guil_step = scale_unit(U_GUIL_STEP, bounds);
  if (L.guil_step < 1)
    L.guil_step = 1;

  L.bt_c = GPoint(cx, L.oy + scale_unit(U_BT_Y, bounds));
  L.bt_r = scale_unit(U_BT_R, bounds);

  // Both ends of all 61 ticks, worked out once: only the colours change between
  // redraws, and the intersections are the one genuinely expensive thing here.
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

  // The maker's mark is not drawn; its place inside the capsule carries a
  // reading instead. The other two sit in the bottom corners, outside the
  // capsule, where the real dial has nothing at all and the hand cannot reach:
  // at zero and sixty minutes the tip only comes down as far as y = 148.
  L.top_slot = GPoint(cx, L.oy + scale_unit(82, bounds));
  L.left_slot = GPoint(L.ox + scale_unit(30, bounds), L.oy + scale_unit(202, bounds));
  L.right_slot = GPoint(L.ox + scale_unit(170, bounds), L.oy + scale_unit(202, bounds));
  L.top_w = scale_unit(68, bounds);
  L.bot_w = scale_unit(56, bounds);

  // 24 rather than 18 for the scale. It is the next rung Pebble offers - there
  // is nothing in between - and it is what the 1.1 scale buys: at the old size
  // the numerals were the smallest thing on a dial whose whole job is to be
  // read at a glance. The jump hour has the aperture to itself and goes to 28.
  L.label_font = fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD);
  L.hour_font = fonts_get_system_font(FONT_KEY_GOTHIC_28_BOLD);

  for (int i = 0; i < SLOT_FONT_COUNT; i++)
    L.slot_fonts[i] = fonts_get_system_font(SLOT_FONT_KEYS[i]);
}

static GColor hex(uint32_t rgb) {
  return GColorFromHEX(rgb);
}

// Pebble draws text from the top of a box whose height is the font's line
// height, and a digit's ink sits low in that box - there is more room above the
// cap than below the baseline. Centring the box therefore leaves the digits
// sitting low, which is what made the hour look off centre in its aperture.
//
// There is no API for cap metrics, so the correction is measured: at 24 point
// the ink came out 2.5 pixels below the centre of its box. height/8 matches
// that and stays within a pixel at the other sizes used here.
static void text_centered(GContext *ctx, const char *s, GFont font,
                          GPoint center, int width, int height) {
  const GRect box = GRect(center.x - width / 2,
                          center.y - height / 2 - 2 - height / 8,
                          width, height + 4);
  graphics_draw_text(ctx, s, font, box, GTextOverflowModeTrailingEllipsis,
                     GTextAlignmentCenter, NULL);
}

// One nested outline of the capsule: a rectangle whose ends are fully rounded,
// struck about the segment joining the two centres.
static void stadium(GContext *ctx, int r) {
  graphics_draw_round_rect(ctx,
      GRect(L.top_c.x - r, L.top_c.y - r, r * 2, (L.bot_c.y - L.top_c.y) + r * 2), r);
}

// Sets the reading at the largest size that still fits, so every complication
// fills its slot rather than leaving short values looking lost.
static void draw_widget(GContext *ctx, const char *s, GColor color,
                        GPoint slot, int width, int from) {
  if (!s || s[0] == '\0')
    return;

  graphics_context_set_text_color(ctx, color);

  for (int i = from; i < SLOT_FONT_COUNT; i++) {
    const GSize size = graphics_text_layout_get_content_size(
        s, L.slot_fonts[i], GRect(0, 0, 200, 60),
        GTextOverflowModeTrailingEllipsis, GTextAlignmentCenter);

    // The smallest font is used whether it fits or not; there is nothing below
    // it, and a slightly wide reading beats no reading.
    if (size.w <= width || i == SLOT_FONT_COUNT - 1) {
      text_centered(ctx, s, L.slot_fonts[i], slot, width + 16, size.h);
      return;
    }
  }
}

void dial_draw(GContext *ctx, GRect bounds, const DialState *st) {
  const Colorway *cw = st->cw;
  const int minutes = st->now->tm_min;

  graphics_context_set_antialiased(ctx, true);

  // The dial runs to the screen border, so the face sits flush inside the
  // watch's own bezel rather than inside a painted one.
  graphics_context_set_fill_color(ctx, hex(cw->dial));
  graphics_fill_rect(ctx, bounds, 0, GCornerNone);

  graphics_context_set_stroke_width(ctx, 1);
  graphics_context_set_stroke_color(ctx, hex(cw->guilloche));
  for (int r = L.guil_first; r > L.guil_step; r -= L.guil_step)
    stadium(ctx, r);

  // Each outline is two passes rather than a wider stroke: draw_round_rect
  // takes no stroke width, so the second one a pixel in gives the weight the
  // printed lines have.
  graphics_context_set_stroke_color(ctx, hex(cw->caps_out));
  stadium(ctx, L.caps_out);
  stadium(ctx, L.caps_out - 1);
  graphics_context_set_stroke_color(ctx, hex(cw->caps_in));
  stadium(ctx, L.caps_in);
  stadium(ctx, L.caps_in - 1);

  // Minute track. Every fifth tick is drawn heavier, and on three of the dials
  // in the range it is a different colour as well.
  for (int m = 0; m <= 60; m++) {
    const bool major = (m % 5) == 0;
    graphics_context_set_stroke_color(ctx, hex(major ? cw->tick_major : cw->tick_minor));
    graphics_context_set_stroke_width(ctx, major ? 3 : 1);
    graphics_draw_line(ctx, L.tick_in[m], L.tick_out[m]);
  }

  graphics_context_set_text_color(ctx, hex(cw->numeral));
  for (int i = 0; i < LABEL_COUNT; i++)
    text_centered(ctx, LABELS[i].s, L.label_font, L.label[i], 44, 24);

  // Jump hour. The disc carries the hour and steps round on the hour; the
  // aperture is a countersunk port in the lower half of the capsule, on the
  // same centre its bottom is struck from.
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
  // A rim in the capsule's own line colour. On the watch the port's edge is a
  // shadow under a polished chamfer; without something standing in for it the
  // steel surround and the disc are two flat tones and the aperture stops
  // reading as a hole at all.
  graphics_context_set_fill_color(ctx, hex(cw->caps_out));
  graphics_fill_circle(ctx, L.bot_c, L.ap_win + 2);
  graphics_context_set_fill_color(ctx, hex(cw->disc));
  graphics_fill_circle(ctx, L.bot_c, L.ap_win);
  graphics_context_set_text_color(ctx, hex(cw->disc_text));
  text_centered(ctx, hour, L.hour_font, L.bot_c, L.ap_win * 2 + 8, 28);

  draw_widget(ctx, st->left_text,
              st->left_highlight ? hex(cw->hand) : hex(cw->info), L.left_slot, L.bot_w, 1);
  draw_widget(ctx, st->right_text,
              st->right_highlight ? hex(cw->hand) : hex(cw->info), L.right_slot, L.bot_w, 1);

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

  // The retrograde hand: a plain parallel baton with a short counterweight, in
  // one flat colour. Nothing on these hands tapers and there is no lume stripe
  // - that is the Timeline's hand, not this one.
  //
  // Its length is fixed while the track's distance from the pivot is not, so
  // the tip overshoots the ticks at the sides and only just enters them at the
  // top. That is what the real hand does, and it is the clearest sign that the
  // scale is a stadium rather than an arc.
  const int32_t angle = minute_angle(minutes);
  graphics_context_set_stroke_color(ctx, hex(cw->hand));
  graphics_context_set_stroke_width(ctx, 5);
  graphics_draw_line(ctx, polar(angle + TRIG_MAX_ANGLE / 2, L.tail),
                          polar(angle, L.hand));
  graphics_context_set_fill_color(ctx, hex(cw->hub));
  graphics_fill_circle(ctx, L.pivot, L.hub);

  // Last, because this slot is the one place on the dial the hand sweeps over.
  // The real watch has its mark painted under the hand; a reading has to stay
  // readable, so here the hand passes behind it.
  draw_widget(ctx, st->top_text,
              st->top_highlight ? hex(cw->hand) : hex(cw->info), L.top_slot, L.top_w, 1);
}
