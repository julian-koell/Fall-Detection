#include "fall_detection.h"
#include <math.h>
#include <stdio.h>

#define ACCEL_SENSITIVITY 4096.0f
#define GYRO_SENSITIVITY  65.5f

#define FREE_FALL_THRESHOLD_G   0.6f
#define IMPACT_THRESHOLD_G      2.5f
#define GYRO_THRESHOLD_DPS      150.0f
#define STILL_ACCEL_MIN_G       0.8f
#define STILL_ACCEL_MAX_G       1.2f
#define STILL_GYRO_MAX_DPS      30.0f

#define FREE_FALL_TIMEOUT_MS    500
#define IMPACT_SETTLE_MS        1000
#define STILLNESS_DURATION_MS   1500

static fall_state_t current_state = FALL_STATE_IDLE;
static uint32_t state_start_ms = 0;

void fall_detection_init(void) {
    current_state = FALL_STATE_IDLE;
    state_start_ms = 0;
}

fall_state_t fall_detection_get_state(void) {
    return current_state;
}

bool fall_detection_update(const mpu6050_data_t *raw_data, uint32_t now_ms) {
    float ax = raw_data->accel_x / ACCEL_SENSITIVITY;
    float ay = raw_data->accel_y / ACCEL_SENSITIVITY;
    float az = raw_data->accel_z / ACCEL_SENSITIVITY;

    float gx = raw_data->gyro_x / GYRO_SENSITIVITY;
    float gy = raw_data->gyro_y / GYRO_SENSITIVITY;
    float gz = raw_data->gyro_z / GYRO_SENSITIVITY;

    float svm = sqrtf(ax * ax + ay * ay + az * az);
    float gyro_mag = sqrtf(gx * gx + gy * gy + gz * gz);

    switch (current_state) {
        case FALL_STATE_IDLE:
            if (svm < FREE_FALL_THRESHOLD_G) {
                current_state = FALL_STATE_FREE_FALL;
                state_start_ms = now_ms;
                printf("[FALL] Free-fall detected! SVM=%.2fg\n", svm);
            }
            break;

        case FALL_STATE_FREE_FALL:
            if (svm > IMPACT_THRESHOLD_G && gyro_mag > GYRO_THRESHOLD_DPS) {
                current_state = FALL_STATE_IMPACT_WAIT;
                state_start_ms = now_ms;
                printf("[FALL] Impact detected! SVM=%.2fg, Gyro=%.1fdps\n", svm, gyro_mag);
            } else if ((now_ms - state_start_ms) > FREE_FALL_TIMEOUT_MS) {
                current_state = FALL_STATE_IDLE;
            }
            break;

        case FALL_STATE_IMPACT_WAIT:
            if ((now_ms - state_start_ms) >= IMPACT_SETTLE_MS) {
                current_state = FALL_STATE_STILLNESS_CHECK;
                state_start_ms = now_ms;
            }
            break;

        case FALL_STATE_STILLNESS_CHECK:
            if (svm < STILL_ACCEL_MIN_G || svm > STILL_ACCEL_MAX_G || gyro_mag > STILL_GYRO_MAX_DPS) {
                printf("[FALL] Movement detected after impact, cancelling.\n");
                current_state = FALL_STATE_IDLE;
            } else if ((now_ms - state_start_ms) >= STILLNESS_DURATION_MS) {
                current_state = FALL_STATE_CONFIRMED;
                printf("[ALERT] >>> FALL CONFIRMED! <<<\n");
                return true;
            }
            break;

        case FALL_STATE_CONFIRMED:
            current_state = FALL_STATE_IDLE;
            break;
    }

    return false;
}
