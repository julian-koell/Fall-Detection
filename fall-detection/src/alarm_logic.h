#ifndef ALARM_LOGIC_H
#define ALARM_LOGIC_H

#include <stdbool.h>
#include <stdint.h>

#include "fall_status.h"

/* Timing in milliseconds */
#define DEBOUNCE_MS       30
#define HOLD_MS           2000
#define COUNTDOWN_MS      10000
#define PULSE_MS          500

typedef struct
{
    fall_status_t status;      /* emergency call that has been sent */

    bool countdown;            /* fall detected, call not sent yet */
    uint32_t countdown_start;

    bool raw;                  /* button before debouncing */
    bool pressed;              /* button after debouncing */
    uint32_t raw_change;
    uint32_t press_start;
    bool press_used;           /* wait for release before the next action */

    bool confirming;           /* "beep beep" is playing */
    uint32_t confirm_start;
} alarm_logic_t;

void alarm_logic_init(alarm_logic_t *a);

/* Call about every 10 ms. Returns true if the buzzer should be on. */
bool alarm_logic_update(alarm_logic_t *a, bool fall, bool button_down,
                        uint32_t now);

#endif
