#pragma once
#include <pebble.h>

/*
 * Responsible for managing the sunrise/sunset calculation
 */

// default day times
#define DAY_END_MINUTE 1440
#define MINUTES_PER_HALF_DAY 720
#define RING_DUAL_MIN_GAP_MINUTES 40
#define TWILIGHT_DURATION 30
#define SUNRISE_DURATION 60

// default sunrise at 6:00am, default sunset at 6:00pm:
#define DEFAULT_SUNRISE_TIME 360
#define DEFAULT_SUNSET_TIME 1080

// persistent storage
#define LOCATION_DATA_KEY 50
#define SOLAR_DATA_KEY 51

typedef struct {
  float lat;
  float lng;
  float tzOffset;
  time_t lastUpdatedTime;
} LocationInfo;

typedef struct {
  int sunsetMinute;
  int sunriseMinute;
} SolarInfo;

/**
 * Initialize solar utils (loads from persistent storage)
 */
void solarUtils_init();

void solarUtils_setSolarMinutes(int sunrise, int sunset);

void solarUtils_updateLocation(LocationInfo loc);

void solarUtils_recalculateSolarData();

extern SolarInfo currentSolarInfo;

/*
 * Determines if it is night time based on solar data for the given minutes since midnight
 */
bool isNightTime(int currentMinutes);

typedef struct {
  int start; // inclusive, 0..719
  int end;   // exclusive, 1..720 (start < end)
} RingSpan;

typedef struct {
  bool showSunrise;
  int sunriseMinute12; // 0..719 (valid when showSunrise is true)
  bool showSunset;
  int sunsetMinute12;  // 0..719 (valid when showSunset is true)
  int daySpanCount;    // 0, 1, or 2
  RingSpan daySpans[2];
} SolarRing12H;

/*
 * Computes the 12-hour outer ring layout (visible sunrise/sunset markers and
 * day spans in 0..720, where 0 is 12 o'clock) for the given minute of day.
 */
SolarRing12H solarUtils_getRing12H(int currentMinute);
