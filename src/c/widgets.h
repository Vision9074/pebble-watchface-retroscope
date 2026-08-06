// Complication readings.
//
// Each renders as one short string; slots fit about six characters.

#pragma once

#include <pebble.h>

typedef enum {
  WidgetNone = 0,
  WidgetTime,
  WidgetDate,
  WidgetBattery,
  WidgetSteps,
  WidgetHeart,
  WidgetWeather
} WidgetKind;

typedef enum {
  DateWdayD = 0,   // Tue 4
  DateWdayDD,      // Tue 04
  DateMonD,        // Aug 4
  DateDMon,        // 4 Aug
  DateMD,          // 8/4
  DateDM,          // 4/8
  DateMMDD,        // 08-04
  DateWday         // Tue
} DateFormat;

typedef struct {
  struct tm *now;
  DateFormat date_format;
  int battery;
  bool charging;
  int steps;         // negative when unavailable
  int heart;         // zero or negative when unavailable
  int temp;          // degrees
  bool temp_valid;   // false until the phone has sent a reading
} WidgetState;

WidgetKind widget_kind_from_string(const char *s);
DateFormat date_format_from_string(const char *s);

// Writes at most `size` bytes including the terminator.
void widget_text(WidgetKind kind, const WidgetState *state, char *out, size_t size);
