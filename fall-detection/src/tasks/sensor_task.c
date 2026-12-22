
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

#include "FreeRTOS.h"
#include "task.h"

#include "mpu6050.h"
#include "sensor_task.h"
#include "fall_detection.h"

/* 1 = print raw values at 5 Hz (hides the other messages) */
#define PRINT_SENSOR_DATA 0

void sensor_task(void *pvParameters)
{
    TaskHandle_t alarm_handle = (TaskHandle_t) pvParameters;

    mpu6050_data_t sensor_data;

    printf("\nInitializing MPU-6050...\n");

    // Initialize sensor
    if (!mpu6050_init())
    {
        printf("ERROR: MPU-6050 initialization failed!\n");
        printf("Check wiring and I2C connections.\n");
        i2c_diagnostic(); //run diagnostics

        // Stop this task
        vTaskDelete(NULL);
    }

    fall_detection_init();

    printf("MPU-6050 initialized successfully!\n");
    printf("Starting sensor readings...\n\n");

    // Task timing
    TickType_t last_wake_time = xTaskGetTickCount();

    const TickType_t sampling_period = pdMS_TO_TICKS(20);
    uint32_t print_div = 0;

    while (1)
    {
        if (mpu6050_read(&sensor_data))
        {
            uint32_t now_ms = xTaskGetTickCount() * portTICK_PERIOD_MS;
            bool fall_detected = fall_detection_update(&sensor_data, now_ms);

            if (fall_detected)
            {
                xTaskNotifyGive(alarm_handle);
            }

            // Print raw readings at 5 Hz (every 10 samples) to avoid flooding USB serial
            if (PRINT_SENSOR_DATA && ++print_div >= 10)
            {
                print_div = 0;
                printf(
                    "ACC: X=%6d Y=%6d Z=%6d | "
                    "GYRO: X=%6d Y=%6d Z=%6d | "
                    "TEMP: %d\n",

                    sensor_data.accel_x,
                    sensor_data.accel_y,
                    sensor_data.accel_z,

                    sensor_data.gyro_x,
                    sensor_data.gyro_y,
                    sensor_data.gyro_z,

                    sensor_data.temperature
                );
            }
        }
        else
        {
            printf("ERROR: Failed to read MPU-6050!\n");
        }

        // Wait until next sampling period
        vTaskDelayUntil(
            &last_wake_time,
            sampling_period
        );
    }
}
