#ifndef TIMER_H
#define TIMER_H

#include <stdint.h>

typedef enum {
    TIMER_IDLE = 0,
    TIMER_SET,
    TIMER_RUNNING,
    TIMER_DONE
} timer_state_t;

extern volatile timer_state_t timer_state;
extern volatile uint16_t remaining_seconds;
extern volatile uint8_t tick_1s;

void PIT_Init_1s(void);

#endif
