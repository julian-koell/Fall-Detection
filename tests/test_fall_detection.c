#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include "mpu6050.h"
#include "fall_detection.h"

static mpu6050_data_t make_sample(float ax, float ay, float az, float gx, float gy, float gz) {
    mpu6050_data_t d = {0};
    d.accel_x = (int16_t)(ax * 4096.0f);
    d.accel_y = (int16_t)(ay * 4096.0f);
    d.accel_z = (int16_t)(az * 4096.0f);
    d.gyro_x  = (int16_t)(gx * 65.5f);
    d.gyro_y  = (int16_t)(gy * 65.5f);
    d.gyro_z  = (int16_t)(gz * 65.5f);
    return d;
}

static bool feed_duration(uint32_t *now_ms, uint32_t duration_ms, mpu6050_data_t sample) {
    bool triggered = false;
    uint32_t steps = duration_ms / 20;
    for (uint32_t i = 0; i < steps; i++) {
        if (fall_detection_update(&sample, *now_ms)) {
            triggered = true;
        }
        *now_ms += 20;
    }
    return triggered;
}

int main(void) {
    uint32_t now_ms = 0;
    bool result;

    printf("=== Test 1: Normal Walking ===\n");
    fall_detection_init();
    result = false;
    result |= feed_duration(&now_ms, 1000, make_sample(0.0f, 0.0f, 1.0f, 5.0f, 5.0f, 0.0f));
    result |= feed_duration(&now_ms, 200,  make_sample(0.2f, 0.3f, 1.6f, 40.0f, 20.0f, 10.0f));
    result |= feed_duration(&now_ms, 2000, make_sample(0.0f, 0.0f, 1.0f, 5.0f, 0.0f, 0.0f));
    printf("Result: %s (Expected: NO FALL)\n\n", result ? "FALL DETECTED" : "NO FALL");

    printf("=== Test 2: Real Fall ===\n");
    fall_detection_init();
    result = false;
    result |= feed_duration(&now_ms, 1000, make_sample(0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f));
    result |= feed_duration(&now_ms, 200,  make_sample(0.1f, 0.1f, 0.26f, 80.0f, 60.0f, 20.0f));
    result |= feed_duration(&now_ms, 100,  make_sample(2.0f, 1.5f, 2.5f, 180.0f, 150.0f, 50.0f));
    result |= feed_duration(&now_ms, 3000, make_sample(1.0f, 0.0f, 0.0f, 2.0f, 1.0f, 0.0f));
    printf("Result: %s (Expected: FALL DETECTED)\n\n", result ? "FALL DETECTED" : "NO FALL");

    printf("=== Test 3: Jump / Quick Recovery ===\n");
    fall_detection_init();
    result = false;
    result |= feed_duration(&now_ms, 200,  make_sample(0.1f, 0.1f, 0.2f, 50.0f, 50.0f, 0.0f));
    result |= feed_duration(&now_ms, 100,  make_sample(1.5f, 1.5f, 2.5f, 200.0f, 100.0f, 0.0f));
    result |= feed_duration(&now_ms, 1000, make_sample(0.0f, 0.0f, 1.0f, 10.0f, 10.0f, 0.0f));
    result |= feed_duration(&now_ms, 1000, make_sample(0.2f, 0.2f, 1.3f, 80.0f, 40.0f, 20.0f));
    printf("Result: %s (Expected: NO FALL)\n\n", result ? "FALL DETECTED" : "NO FALL");

    return 0;
}
