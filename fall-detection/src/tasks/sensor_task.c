
#include <stdio.h>

#include "FreeRTOS.h"
#include "task.h"

#include "mpu6050.h"
#include "sensor_task.h"


void sensor_task(void *pvParameters)
{
    (void) pvParameters;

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

    printf("MPU-6050 initialized successfully!\n");
    printf("Starting sensor readings...\n\n");

    // Task timing
    TickType_t last_wake_time = xTaskGetTickCount();

    const TickType_t sampling_period = pdMS_TO_TICKS(100);

    while (1)
    {
        if (mpu6050_read(&sensor_data))
        {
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
