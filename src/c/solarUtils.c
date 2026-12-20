#include "solarUtils.h"
#include <pebble.h>

SolarInfo currentSolarInfo = {
  .sunriseMinute = DEFAULT_SUNRISE_TIME,
  .sunsetMinute  = DEFAULT_SUNSET_TIME
};

void solarUtils_init() {
  if (persist_exists(SOLAR_DATA_KEY)) {
    persist_read_data(SOLAR_DATA_KEY, &currentSolarInfo, sizeof(SolarInfo));
  }
}

void solarUtils_setSolarMinutes(int sunrise, int sunset) {
  // skip the flash write when the times haven't moved
  if (currentSolarInfo.sunriseMinute == sunrise &&
      currentSolarInfo.sunsetMinute == sunset) {
    return;
  }

  currentSolarInfo.sunriseMinute = sunrise;
  currentSolarInfo.sunsetMinute = sunset;
  persist_write_data(SOLAR_DATA_KEY, &currentSolarInfo, sizeof(SolarInfo));
}

void solarUtils_updateLocation(LocationInfo loc) {
  // Location is used by JS to compute solar data; persist it for reference
  if (loc.lat != 0 && loc.lng != 0) {
    persist_write_data(LOCATION_DATA_KEY, &loc, sizeof(LocationInfo));
  }
  // Sunrise/sunset calculations are now performed on the JS side.
  // The minutes are pushed back via WEATHER_SUNRISE_MINUTE / WEATHER_SUNSET_MINUTE
  // message keys and set directly into currentSolarInfo in messaging.c.
}

void solarUtils_recalculateSolarData() {
  // No-op: solar data now comes from JS.
  // Retained so call sites in main.c don't need changes.
}

bool isNightTime(int currentMinutes) {
  return (currentMinutes >= currentSolarInfo.sunsetMinute ||
          currentMinutes <  currentSolarInfo.sunriseMinute);
}

static int normalize_minute(int minute) {
  minute %= DAY_END_MINUTE;
  return minute < 0 ? minute + DAY_END_MINUTE : minute;
}

static void add_clipped_span(SolarRing12H *ring, int segStart, int segEnd,
                             int winStart, int winEnd) {
  int a = segStart > winStart ? segStart : winStart;
  int b = segEnd < winEnd ? segEnd : winEnd;
  if (a < b && ring->daySpanCount < 2) {
    ring->daySpans[ring->daySpanCount].start = a - winStart;
    ring->daySpans[ring->daySpanCount].end = b - winStart;
    ring->daySpanCount++;
  }
}

SolarRing12H solarUtils_getRing12H(int currentMinute) {
  SolarRing12H ring = {0};
  int now = normalize_minute(currentMinute);
  int sunrise = normalize_minute(currentSolarInfo.sunriseMinute);
  int sunset = normalize_minute(currentSolarInfo.sunsetMinute);

  if (sunrise == sunset) {
    return ring;
  }

  // Dual-event mode (e.g., winter with late sunrise and early sunset):
  // when sunrise is in AM, sunset is in PM, and the full day leaves enough
  // room between the two markers on a 12-hour dial, show both events and the
  // continuous day arc wrapping across 12 o'clock.
  int dayDuration = sunset - sunrise;
  if (sunrise < MINUTES_PER_HALF_DAY && sunset >= MINUTES_PER_HALF_DAY &&
      dayDuration < MINUTES_PER_HALF_DAY - RING_DUAL_MIN_GAP_MINUTES) {
    ring.showSunrise = true;
    ring.sunriseMinute12 = sunrise;
    ring.showSunset = true;
    ring.sunsetMinute12 = sunset - MINUTES_PER_HALF_DAY;

    ring.daySpans[ring.daySpanCount++] =
        (RingSpan){sunrise, MINUTES_PER_HALF_DAY};
    if (ring.sunsetMinute12 > 0) {
      ring.daySpans[ring.daySpanCount++] = (RingSpan){0, ring.sunsetMinute12};
    }
    return ring;
  }

  // Single 12-hour window mode: show only the day spans and twilight event(s)
  // that fall within the current AM [0, 720) or PM [720, 1440) range.
  int winStart = (now < MINUTES_PER_HALF_DAY) ? 0 : MINUTES_PER_HALF_DAY;
  int winEnd = winStart + MINUTES_PER_HALF_DAY;

  if (sunrise >= winStart && sunrise < winEnd) {
    ring.showSunrise = true;
    ring.sunriseMinute12 = sunrise - winStart;
  }
  if (sunset >= winStart && sunset < winEnd) {
    ring.showSunset = true;
    ring.sunsetMinute12 = sunset - winStart;
  }

  if (sunrise < sunset) {
    add_clipped_span(&ring, sunrise, sunset, winStart, winEnd);
  } else {
    // Day wraps across midnight (e.g. far-away manual location/timezone)
    add_clipped_span(&ring, sunrise, DAY_END_MINUTE, winStart, winEnd);
    add_clipped_span(&ring, 0, sunset, winStart, winEnd);
  }

  return ring;
}
