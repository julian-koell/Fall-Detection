
#include <stdio.h>

#include "pico/stdlib.h"

#include "FreeRTOS.h"
#include "task.h"

#include "tasks/sensor_task.h"
#include "tasks/web_server.h"
#include "tasks/alarm_task.h"

int main(void)
{
    // Initialize standard I/O
    stdio_init_all();

    // Give USB serial some time to initialize
    sleep_ms(2000);

    printf("\n");
    printf("=============================\n");
    printf("   Fall Detection System\n");
    printf("=============================\n");

    // Created first, because the sensor task notifies it
    TaskHandle_t alarm_handle = NULL;

    if (xTaskCreate(alarm_task, "Alarm Task", 1024, NULL, 3,
                    &alarm_handle) != pdPASS)
    {
        printf("ERROR: Could not create alarm task!\n");

        while (1)
        {
            tight_loop_contents();
        }
    }

    // Create sensor task
    BaseType_t task_status = xTaskCreate(
        sensor_task,
        "Sensor Task",
        1024,
        alarm_handle,
        2,
        NULL
    );

    if (task_status != pdPASS)
    {
        printf("ERROR: Could not create sensor task!\n");

        while (1)
        {
            tight_loop_contents();
        }
    }

    BaseType_t web_status = xTaskCreate(
        web_server_task,
        "Web Server",
        2048,
        NULL,
        2,
        NULL
    );

    if (web_status != pdPASS)
    {
        printf("ERROR: Could not create Web Server task!\n");

        while (1)
        {
            tight_loop_contents();
        }
    }

    printf("Starting FreeRTOS scheduler...\n");

    // Start FreeRTOS
    vTaskStartScheduler();

    // Should never reach here
    while (1)
    {
        tight_loop_contents();
    }

    return 0;
}
