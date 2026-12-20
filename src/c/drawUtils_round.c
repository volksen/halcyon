#ifdef PBL_ROUND

#include "drawUtils.h"
#include "settings.h"
#include "solarUtils.h"
#include "utils.h"

static ColorTheme currentTheme;

void draw_center_layer(Layer *layer, GContext *ctx) {
  currentTheme = getCurrentColorTheme();
  GRect bounds = layer_get_bounds(layer);
  graphics_context_set_fill_color(ctx, currentTheme.bgColor);

  // Draw the background circle
  graphics_fill_radial(ctx, bounds, GOvalScaleModeFitCircle, bounds.size.w / 2,
                       0, TRIG_MAX_ANGLE);

  // Parameters for pips
  int numPips = 24;        // Number of pips (adjust as needed)
  int pip_length = 3;      // Length for smaller pips
  int long_pip_length = 4; // Length for cardinal direction pips (longer)

  // Loop to draw the pips (24 evenly spaced positions = every 30 minutes)
  for (int i = 0; i < numPips; i++) {
    // On the 12-hour layout (starting at 12:00 at the top), even indices are
    // full hours and odd indices are half-hours.
    bool is_hour_pip = (i % 2 == 0);
    bool is_major_pip = (i % 6 == 0); // 12, 3, 6, 9

    bool should_draw_pip = false;
    switch (globalSettings.pipVisibility) {
    case PIP_SHOW_ALL:
      should_draw_pip = is_hour_pip;
      break;
    case PIP_SHOW_HALF_HOURS:
      should_draw_pip = true;
      break;
    case PIP_SHOW_MAJOR:
      should_draw_pip = is_major_pip;
      break;
    case PIP_HIDDEN:
      should_draw_pip = false;
      break;
    }

    if (!should_draw_pip)
      continue;

    int length = is_major_pip ? long_pip_length : pip_length;

    // Set color based on pip type: primary for hours, secondary for half-hours
    graphics_context_set_stroke_color(ctx, is_hour_pip
                                               ? currentTheme.pipColorPrimary
                                               : currentTheme.pipColorSecondary);
    graphics_context_set_stroke_width(ctx, 3);

    int angle = (i * TRIG_MAX_ANGLE) / numPips;

    GPoint start = gpoint_from_polar(bounds, GOvalScaleModeFitCircle, angle);
    GPoint end = gpoint_from_polar(bounds, GOvalScaleModeFitCircle, angle);

    end.x -= (length * sin_lookup(angle) / TRIG_MAX_RATIO);
    end.y += (length * cos_lookup(angle) / TRIG_MAX_RATIO);

    graphics_draw_line(ctx, start, end);
  }
}

void draw_ring_layer(Layer *layer, GContext *ctx) {
  currentTheme = getCurrentColorTheme();
  GRect bounds = layer_get_bounds(layer);

  // Expand bounds to avoid antialiasing artifacts at the screen edge
  const int expansion = 2;
  GRect draw_bounds =
      grect_inset(bounds, GEdgeInsets(-expansion, -expansion, -expansion, -expansion));

  int thickness = RING_THICKNESS;
  int expanded_thickness = thickness + expansion;
  int expanded_edge_thickness = EDGE_THICKNESS + expansion;

  int strokeWidth = RING_STROKE_WIDTH;

  // Draw outer ring
  graphics_context_set_fill_color(ctx, currentTheme.ringStrokeColor);
  graphics_fill_radial(ctx, draw_bounds, GOvalScaleModeFitCircle,
                       expanded_edge_thickness, 0, TRIG_MAX_ANGLE);

  // Get current time on the 12-hour dial (0 = 12 o'clock at top)
  struct tm *timeInfo = getCurrentTime();
  int currentMinute = timeInfo->tm_hour * 60 + timeInfo->tm_min;
  int currentMinute12 = currentMinute % MINUTES_PER_HALF_DAY;

  // Calculate sun position using polar coordinates (using original bounds)
  GRect sunBoundingRect =
      GRect(bounds.origin.x + SUN_INSET, bounds.origin.y + SUN_INSET,
            bounds.size.w - SUN_INSET * 2, bounds.size.h - SUN_INSET * 2);
  int angle = (currentMinute12 * TRIG_MAX_ANGLE) / MINUTES_PER_HALF_DAY;
  GPoint sunPos =
      gpoint_from_polar(sunBoundingRect, GOvalScaleModeFitCircle, angle);

  // Compute visible day spans and sunrise/sunset events on the 12-hour ring
  SolarRing12H ring = solarUtils_getRing12H(currentMinute);

  // Draw the night area as the whole ring, then the day spans on top of it
  graphics_context_set_fill_color(ctx, currentTheme.ringNightColor);
  graphics_fill_radial(ctx, draw_bounds, GOvalScaleModeFitCircle,
                       expanded_thickness, 0, TRIG_MAX_ANGLE);

  graphics_context_set_fill_color(ctx, currentTheme.ringDayColor);
  for (int i = 0; i < ring.daySpanCount; i++) {
    int startAngle =
        (ring.daySpans[i].start * TRIG_MAX_ANGLE) / MINUTES_PER_HALF_DAY;
    int endAngle =
        (ring.daySpans[i].end * TRIG_MAX_ANGLE) / MINUTES_PER_HALF_DAY;
    graphics_fill_radial(ctx, draw_bounds, GOvalScaleModeFitCircle,
                         expanded_thickness, startAngle, endAngle);
  }

  // Arc length for visible sunrise/sunset blocks
  int arcLength = TRIG_MAX_ANGLE / 30;
  // slightly narrower arc stroke on gabbro
#if defined(PBL_PLATFORM_GABBRO)
  int arcStroke = TRIG_MAX_ANGLE / 270;
#else
  int arcStroke = TRIG_MAX_ANGLE / 180;
#endif

  int sunriseAngle =
      (ring.sunriseMinute12 * TRIG_MAX_ANGLE) / MINUTES_PER_HALF_DAY;
  int sunsetAngle =
      (ring.sunsetMinute12 * TRIG_MAX_ANGLE) / MINUTES_PER_HALF_DAY;

  graphics_context_set_fill_color(ctx, currentTheme.ringStrokeColor);
  if (ring.showSunrise) {
    graphics_fill_radial(ctx, draw_bounds, GOvalScaleModeFitCircle,
                         expanded_thickness,
                         sunriseAngle - arcLength / 2 - arcStroke,
                         sunriseAngle + arcLength / 2 + arcStroke);
  }
  if (ring.showSunset) {
    graphics_fill_radial(ctx, draw_bounds, GOvalScaleModeFitCircle,
                         expanded_thickness,
                         sunsetAngle - arcLength / 2 - arcStroke,
                         sunsetAngle + arcLength / 2 + arcStroke);
  }

  if (ring.showSunrise) {
    graphics_context_set_fill_color(ctx, currentTheme.ringSunriseColor);
    graphics_fill_radial(ctx, draw_bounds, GOvalScaleModeFitCircle,
                         expanded_thickness, sunriseAngle - arcLength / 2,
                         sunriseAngle + arcLength / 2);
  }
  if (ring.showSunset) {
    graphics_context_set_fill_color(ctx, currentTheme.ringSunsetColor);
    graphics_fill_radial(ctx, draw_bounds, GOvalScaleModeFitCircle,
                         expanded_thickness, sunsetAngle - arcLength / 2,
                         sunsetAngle + arcLength / 2);
  }

  // Draw the sun position
  graphics_context_set_stroke_width(ctx, strokeWidth);
  graphics_context_set_fill_color(ctx, currentTheme.sunFillColor);
  graphics_context_set_stroke_color(ctx, currentTheme.sunStrokeColor);
  graphics_fill_circle(ctx, sunPos, SUN_DIAMETER);
  graphics_draw_circle(ctx, sunPos, SUN_DIAMETER);

  //   graphics_context_set_fill_color(ctx, GColorRed);
  // graphics_fill_rect(ctx, sunBoundingRect, 0, GCornerNone);
}

#endif