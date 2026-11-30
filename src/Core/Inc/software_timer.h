#ifndef INC_SOFTWARE_TIMER_H_
#define INC_SOFTWARE_TIMER_H_

#include <stdint.h>

#define MAX_TIMER 5U
#define FSM_PHASE_TIMER 0U

extern volatile uint32_t g_timer_counter[MAX_TIMER];
extern volatile uint8_t g_timer_flag[MAX_TIMER];

/* Compatibility macros */
#define timer_counter g_timer_counter
#define timer_flag    g_timer_flag
#define setTimer      set_timer
#define set_Timer     set_timer
#define timer_Run     timer_run

void software_timer_init(void);
void set_timer(uint8_t index, uint32_t duration_ms);
void timer_run(void);

#endif /* INC_SOFTWARE_TIMER_H_ */
