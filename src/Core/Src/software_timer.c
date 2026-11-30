#include "software_timer.h"
#include "main.h"
#include "scheduler.h"

volatile uint32_t g_timer_counter[MAX_TIMER];
volatile uint8_t g_timer_flag[MAX_TIMER];

void software_timer_init(void) {
  for (uint8_t i = 0U; i < MAX_TIMER; i++) {
    g_timer_counter[i] = 0U;
    g_timer_flag[i] = 0U;
  }
}

void set_timer(uint8_t index, uint32_t duration_ms) {
  uint32_t ticks;
  if (index >= MAX_TIMER)
    return;
  ticks = (duration_ms == 0U) ? 0U : ((duration_ms + TICK_MS - 1U) / TICK_MS);
  g_timer_counter[index] = ticks;
  g_timer_flag[index] = 0U;
}

void timer_run(void) {
  for (uint8_t i = 0U; i < MAX_TIMER; i++) {
    if (g_timer_counter[i] > 0U) {
      g_timer_counter[i]--;
      if (g_timer_counter[i] == 0U)
        g_timer_flag[i] = 1U;
    }
  }
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
  if (htim->Instance == TIM2) {
    SCH_Update();
    timer_run();
  }
}
