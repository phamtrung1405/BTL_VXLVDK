#ifndef INC_BUTTON_H_
#define INC_BUTTON_H_

#include <stdint.h>

#define NUM_BUTTONS  5U

#define BTN_IDX_1    0U
#define BTN_IDX_2    1U
#define BTN_IDX_3    2U
#define BTN_IDX_4    3U
#define BTN_IDX_USER 4U

void button_init(void);
void button_read(void); /* Dang ky chay dinh ky moi 10 ms (1 tick) tren Scheduler */

uint8_t is_button_pressed(uint8_t index);
uint8_t is_button_long_pressed(uint8_t index);
uint8_t is_button_held(uint8_t index);

/* Compatibility aliases */
#define isButtonPressed(idx)     is_button_pressed(idx)
#define isButtonLongPressed(idx) is_button_long_pressed(idx)
#define isButtonHeld(idx)        is_button_held(idx)

#endif /* INC_BUTTON_H_ */