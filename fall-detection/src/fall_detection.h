#ifndef FALL_DETECTION_H
#define FALL_DETECTION_H

#include <stdbool.h>
#include <stdint.h>
#include "mpu6050.h"

typedef enum {
    FALL_STATE_IDLE = 0,
    FALL_STATE_FREE_FALL,
    FALL_STATE_IMPACT_WAIT,
    FALL_STATE_STILLNESS_CHECK,
    FALL_STATE_CONFIRMED
} fall_state_t;

void fall_detection_init(void);
bool fall_detection_update(const mpu6050_data_t *raw_data, uint32_t now_ms);
fall_state_t fall_detection_get_state(void);

#endif
