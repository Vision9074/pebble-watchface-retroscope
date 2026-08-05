// Retroscope - an unofficial Pebble watchface inspired by the Xeric Retroscope
// Jump Hour Retrograde.
//
// Not affiliated with or endorsed by Xeric Watches. No Xeric logo or artwork is
// reproduced. Watchface by vision9074. See NOTICE.
//
// Written in C rather than Alloy: a dial with a colourway table and three
// complications does not fit in Alloy's JavaScript heap, which aborts at
// startup with "memory full" and cannot be enlarged from a mod's manifest.
// See README.md.

#include <pebble.h>

#include "colorways.h"
#include "dial.h"
#include "widgets.h"

#define SETTINGS_VERSION 1

// Persisted under one key so a settings change is a single read and write.
typedef struct {
  int version;
  char colorway[16];
  WidgetKind top;
  WidgetKind left;
  WidgetKind right;
  DateFormat date_format;
  int temp;
  bool temp_valid;
} Settings;

#define PERSIST_KEY_SETTINGS 1

// The monitor only samples on demand, so the heart rate complication asks for
// a reading a minute while it is on screen and lets it idle otherwise.
#define HRM_PERIOD 60

static Window *s_window;
static Layer *s_layer;
static Settings s_settings;

static int s_steps = -1;
static int s_heart = -1;

static void settings_defaults(void) {
  s_settings.version = SETTINGS_VERSION;
  snprintf(s_settings.colorway, sizeof(s_settings.colorway), COLORWAY_DEFAULT);
  s_settings.top = WidgetBattery;
  s_settings.left = WidgetDate;
  s_settings.right = WidgetSteps;
  s_settings.date_format = DateWdayD;
  s_settings.temp = 0;
  s_settings.temp_valid = false;
}

static void settings_load(void) {
  settings_defaults();
  if (persist_exists(PERSIST_KEY_SETTINGS)) {
    Settings stored;
    const int read = persist_read_data(PERSIST_KEY_SETTINGS, &stored, sizeof(stored));
    // Only trust a record written by this version; anything else keeps the
    // defaults rather than reinterpreting a differently shaped struct.
    if (read == (int)sizeof(stored) && stored.version == SETTINGS_VERSION)
      s_settings = stored;
  }
}

static void settings_save(void) {
  persist_write_data(PERSIST_KEY_SETTINGS, &s_settings, sizeof(s_settings));
}

static bool uses_health(WidgetKind k) {
  return k == WidgetSteps || k == WidgetHeart;
}

static bool uses_heart(WidgetKind k) {
  return k == WidgetHeart;
}

static bool any_slot(bool (*pred)(WidgetKind)) {
  return pred(s_settings.top) || pred(s_settings.left) || pred(s_settings.right);
}

static void apply_heart_rate_sampling(void) {
#if defined(PBL_HEALTH)
  health_service_set_heart_rate_sample_period(any_slot(uses_heart) ? HRM_PERIOD : 0);
#endif
}

static void read_health(void) {
  s_steps = -1;
  s_heart = -1;

  if (!any_slot(uses_health))
    return;

#if defined(PBL_HEALTH)
  const time_t start = time_start_of_today();
  const time_t end = time(NULL);

  if (health_service_metric_accessible(HealthMetricStepCount, start, end)
      & HealthServiceAccessibilityMaskAvailable)
    s_steps = (int)health_service_sum_today(HealthMetricStepCount);

  // Peeked rather than availability-checked: the mask for an instantaneous
  // metric is unreliable, and a zero reading already means "no sample yet".
  s_heart = (int)health_service_peek_current_value(HealthMetricHeartRateBPM);
#endif
}

static void layer_update(Layer *layer, GContext *ctx) {
  const GRect bounds = layer_get_bounds(layer);

  const time_t now = time(NULL);
  struct tm *tick = localtime(&now);

  const BatteryChargeState battery = battery_state_service_peek();

  WidgetState values = {
    .now = tick,
    .date_format = s_settings.date_format,
    .battery = battery.charge_percent,
    .charging = battery.is_charging,
    .steps = s_steps,
    .heart = s_heart,
    .temp = s_settings.temp,
    .temp_valid = s_settings.temp_valid
  };

  char top[12];
  char left[12];
  char right[12];
  widget_text(s_settings.top, &values, top, sizeof(top));
  widget_text(s_settings.left, &values, left, sizeof(left));
  widget_text(s_settings.right, &values, right, sizeof(right));

  DialState state = {
    .cw = colorway_find(s_settings.colorway),
    .now = tick,
    .connected = connection_service_peek_pebble_app_connection(),
    .top_text = top,
    .left_text = left,
    .right_text = right,
    // Charging is worth calling out, so a battery complication switches to the
    // hand's colour while the watch is on the charger.
    .top_highlight = battery.is_charging && s_settings.top == WidgetBattery,
    .left_highlight = battery.is_charging && s_settings.left == WidgetBattery,
    .right_highlight = battery.is_charging && s_settings.right == WidgetBattery
  };

  dial_draw(ctx, bounds, &state);
}

// The services are subscribed after the window is pushed, so the layer always
// exists by the time a handler runs - but the guard keeps that from being a
// standing assumption, and covers layer_create having failed.
static void redraw(void) {
  if (s_layer)
    layer_mark_dirty(s_layer);
}

static void tick_handler(struct tm *tick_time, TimeUnits units_changed) {
  read_health();
  redraw();
}

static void connection_handler(bool connected) {
  redraw();
}

static void battery_handler(BatteryChargeState charge) {
  redraw();
}

static void inbox_received(DictionaryIterator *iter, void *context) {
  Tuple *t;

  if ((t = dict_find(iter, MESSAGE_KEY_Colorway)))
    snprintf(s_settings.colorway, sizeof(s_settings.colorway), "%s", t->value->cstring);

  if ((t = dict_find(iter, MESSAGE_KEY_TopWidget)))
    s_settings.top = widget_kind_from_string(t->value->cstring);

  if ((t = dict_find(iter, MESSAGE_KEY_LeftWidget)))
    s_settings.left = widget_kind_from_string(t->value->cstring);

  if ((t = dict_find(iter, MESSAGE_KEY_RightWidget)))
    s_settings.right = widget_kind_from_string(t->value->cstring);

  if ((t = dict_find(iter, MESSAGE_KEY_DateFormat)))
    s_settings.date_format = date_format_from_string(t->value->cstring);

  // Pushed by the phone rather than chosen here.
  if ((t = dict_find(iter, MESSAGE_KEY_WeatherTemp))) {
    s_settings.temp = t->value->int32;
    s_settings.temp_valid = true;
  }

  settings_save();
  apply_heart_rate_sampling();
  read_health();
  redraw();
}

static void window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  const GRect bounds = layer_get_bounds(root);

  dial_layout(bounds);

  s_layer = layer_create(bounds);
  layer_set_update_proc(s_layer, layer_update);
  layer_add_child(root, s_layer);
}

static void window_unload(Window *window) {
  layer_destroy(s_layer);
}

static void init(void) {
  settings_load();

  s_window = window_create();
  window_set_window_handlers(s_window, (WindowHandlers){
    .load = window_load,
    .unload = window_unload
  });
  window_stack_push(s_window, true);

  apply_heart_rate_sampling();
  read_health();

  tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);
  battery_state_service_subscribe(battery_handler);
  connection_service_subscribe((ConnectionHandlers){
    .pebble_app_connection_handler = connection_handler
  });

  app_message_register_inbox_received(inbox_received);
  app_message_open(256, 64);
}

static void deinit(void) {
  app_message_deregister_callbacks();
  connection_service_unsubscribe();
  battery_state_service_unsubscribe();
  tick_timer_service_unsubscribe();
  window_destroy(s_window);
}

int main(void) {
  init();
  app_event_loop();
  deinit();
  return 0;
}
