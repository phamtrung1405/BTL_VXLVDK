#include "fsm_blink_amber.h"

#include "dht20.h"
#include "global.h"
#include "lcd.h"
#include "traffic_light.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define BLINK_AMBER_HALF_PERIOD_TICKS 50U  /* 50 * 10 ms = 500 ms -> 1 Hz */
#define BLINK_ENV_UPDATE_TICKS        100U /* 100 * 10 ms = 1 s */

static uint8_t blink_tick_count = 0U;
static uint8_t amber_on = 0U;
static uint16_t env_tick_count = 0U;
static char last_env_line[17] = "";

static void format_env_line(char out[17]) {
  if (dht20_is_valid() == 0U) {
    (void)snprintf(out, 17U, "T:--.-C  H:--.-%%");
    return;
  }

  float temp = dht20_get_temperature();
  float hum = dht20_get_humidity();

  int32_t t10 = (temp >= 0.0f) ? (int32_t)(temp * 10.0f + 0.5f)
                               : (int32_t)(temp * 10.0f - 0.5f);
  int32_t h10 = (hum >= 0.0f) ? (int32_t)(hum * 10.0f + 0.5f) : 0;

  if (t10 > 999) {
    t10 = 999;
  } else if (t10 < -999) {
    t10 = -999;
  }

  if (h10 > 1000) {
    h10 = 1000;
  }

  int32_t t_abs = (t10 < 0) ? -t10 : t10;
  unsigned int t_int = (unsigned int)(t_abs / 10);
  unsigned int t_frac = (unsigned int)(t_abs % 10);
  unsigned int h_int = (unsigned int)(h10 / 10);
  unsigned int h_frac = (unsigned int)(h10 % 10);

  if (t10 < 0) {
    if (t_int >= 10U) {
      if (h10 >= 1000) {
        (void)snprintf(out, 17U, "T:-%2u.%1uC H:100%% ", t_int, t_frac);
      } else {
        (void)snprintf(out, 17U, "T:-%2u.%1uC H:%2u.%1u%%", t_int, t_frac,
                       h_int, h_frac);
      }
    } else {
      if (h10 >= 1000) {
        (void)snprintf(out, 17U, "T:-%1u.%1uC H:100.0%%", t_int, t_frac);
      } else {
        (void)snprintf(out, 17U, "T:-%1u.%1uC  H:%2u.%1u%%", t_int, t_frac,
                       h_int, h_frac);
      }
    }
  } else {
    if (h10 >= 1000) {
      (void)snprintf(out, 17U, "T:%2u.%1uC H:100.0%%", t_int, t_frac);
    } else {
      (void)snprintf(out, 17U, "T:%2u.%1uC  H:%2u.%1u%%", t_int, t_frac, h_int,
                     h_frac);
    }
  }
}

static void render_env_line_if_changed(void) {
  char line[17];
  format_env_line(line);

  if (strcmp(line, last_env_line) != 0) {
    (void)memcpy(last_env_line, line, sizeof(last_env_line));
    lcd_print_line(1U, line);
  }
}

void fsm_blink_amber_init(void) {
  blink_tick_count = 0U;
  amber_on = 1U;
  env_tick_count = BLINK_ENV_UPDATE_TICKS;
  last_env_line[0] = '\0';

  /* Bat den vang ca 2 tuyen ngay khi vao che do */
  traffic_set(ROAD_1, TL_AMBER);
  traffic_set(ROAD_2, TL_AMBER);

  lcd_print_line(0U, "NIGHT: BLINK YEL");
}

void fsm_blink_amber_run(void) {
  if (g_app_mode != APP_MODE_BLINK_AMBER) {
    return;
  }

  blink_tick_count++;
  if (blink_tick_count >= BLINK_AMBER_HALF_PERIOD_TICKS) {
    blink_tick_count = 0U;
    amber_on = (amber_on == 0U) ? 1U : 0U;

    if (amber_on != 0U) {
      traffic_set(ROAD_1, TL_AMBER);
      traffic_set(ROAD_2, TL_AMBER);
    } else {
      traffic_set(ROAD_1, TL_OFF);
      traffic_set(ROAD_2, TL_OFF);
    }
  }

  env_tick_count++;
  if (env_tick_count >= BLINK_ENV_UPDATE_TICKS) {
    env_tick_count = 0U;
    render_env_line_if_changed();
  }
}
