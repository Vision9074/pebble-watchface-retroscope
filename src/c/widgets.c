#include "widgets.h"

#include <string.h>

static const char *WDAYS[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
static const char *MONTHS[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };

WidgetKind widget_kind_from_string(const char *s) {
  if (!s)                          return WidgetBattery;
  if (strcmp(s, "none") == 0)      return WidgetNone;
  if (strcmp(s, "time") == 0)      return WidgetTime;
  if (strcmp(s, "date") == 0)      return WidgetDate;
  if (strcmp(s, "steps") == 0)     return WidgetSteps;
  if (strcmp(s, "heart") == 0)     return WidgetHeart;
  if (strcmp(s, "weather") == 0)   return WidgetWeather;
  return WidgetBattery;
}

DateFormat date_format_from_string(const char *s) {
  if (!s)                          return DateWdayD;
  if (strcmp(s, "wd_dd") == 0)     return DateWdayDD;
  if (strcmp(s, "mon_d") == 0)     return DateMonD;
  if (strcmp(s, "d_mon") == 0)     return DateDMon;
  if (strcmp(s, "md") == 0)        return DateMD;
  if (strcmp(s, "dm") == 0)        return DateDM;
  if (strcmp(s, "mmdd") == 0)      return DateMMDD;
  if (strcmp(s, "wd") == 0)        return DateWday;
  return DateWdayD;
}

static void format_date(const WidgetState *st, char *out, size_t size) {
  const struct tm *t = st->now;
  const int d = t->tm_mday;
  const int m = t->tm_mon;

  switch (st->date_format) {
    case DateWdayDD: snprintf(out, size, "%s %02d", WDAYS[t->tm_wday], d); break;
    case DateMonD:   snprintf(out, size, "%s %d", MONTHS[m], d); break;
    case DateDMon:   snprintf(out, size, "%d %s", d, MONTHS[m]); break;
    case DateMD:     snprintf(out, size, "%d/%d", m + 1, d); break;
    case DateDM:     snprintf(out, size, "%d/%d", d, m + 1); break;
    case DateMMDD:   snprintf(out, size, "%02d-%02d", m + 1, d); break;
    case DateWday:   snprintf(out, size, "%s", WDAYS[t->tm_wday]); break;
    default:         snprintf(out, size, "%s %d", WDAYS[t->tm_wday], d); break;
  }
}

// No am/pm marker: it will not fit beside the digits, and the dial itself does
// not distinguish morning from evening either.
static void format_time(const WidgetState *st, char *out, size_t size) {
  const struct tm *t = st->now;
  if (clock_is_24h_style()) {
    snprintf(out, size, "%02d:%02d", t->tm_hour, t->tm_min);
  } else {
    int h = t->tm_hour % 12;
    if (h == 0)
      h = 12;
    snprintf(out, size, "%d:%02d", h, t->tm_min);
  }
}

// Five figures will not fit, so anything over 999 steps is abbreviated:
// 7240 reads as "7.2k" and 12400 as "12k".
static void format_steps(int n, char *out, size_t size) {
  if (n < 1000)
    snprintf(out, size, "%d", n);
  else if (n < 10000)
    snprintf(out, size, "%d.%dk", n / 1000, (n % 1000) / 100);
  else
    snprintf(out, size, "%dk", (n + 500) / 1000);
}

void widget_text(WidgetKind kind, const WidgetState *state, char *out, size_t size) {
  switch (kind) {
    case WidgetNone:
      out[0] = '\0';
      break;
    case WidgetTime:
      format_time(state, out, size);
      break;
    case WidgetDate:
      format_date(state, out, size);
      break;
    case WidgetSteps:
      if (state->steps < 0)
        snprintf(out, size, "--");
      else
        format_steps(state->steps, out, size);
      break;
    case WidgetHeart:
      if (state->heart > 0)
        snprintf(out, size, "%d", state->heart);
      else
        snprintf(out, size, "--");
      break;
    case WidgetWeather:
      if (state->temp_valid)
        snprintf(out, size, "%d°", state->temp);
      else
        snprintf(out, size, "--");
      break;
    default:
      snprintf(out, size, "%d%%", state->battery);
      break;
  }
}
