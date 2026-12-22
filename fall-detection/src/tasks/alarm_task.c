#include <stdio.h>

#include "pico/stdlib.h"
#include "hardware/gpio.h"

#include "FreeRTOS.h"
#include "task.h"

#include "alarm_logic.h"
#include "alarm_task.h"
#include "fall_status.h"
#include "web_server.h"
#include "event_log.h"

#define PIN_BUZZER          16   /* active buzzer, high = on */
#define PIN_BUTTON          17   /* to GND, internal pull-up */
#define ADDRESS_PERIOD_MS   10000

void alarm_task(void *params)
{
    (void)params;

    gpio_init(PIN_BUZZER);
    gpio_put(PIN_BUZZER, 0);
    gpio_set_dir(PIN_BUZZER, GPIO_OUT);

    gpio_init(PIN_BUTTON);
    gpio_set_dir(PIN_BUTTON, GPIO_IN);
    gpio_pull_up(PIN_BUTTON);

    alarm_logic_t alarm;
    alarm_logic_init(&alarm);

    fall_status_t sent = FALL_STATUS_NONE;
    bool countdown = false;
    uint32_t last_address = 0;

    while (1)
    {
        uint32_t now = to_ms_since_boot(get_absolute_time());

        /* The sensor task notifies this task when it confirms a fall */
        bool fall = ulTaskNotifyTake(pdTRUE, 0) > 0;
        bool button_down = !gpio_get(PIN_BUTTON);

        gpio_put(PIN_BUZZER,
                 alarm_logic_update(&alarm, fall, button_down, now));

        /* Publish countdown information for the web dashboard */
        uint32_t remaining_ms = 0;

        if (alarm.countdown)
        {
            uint32_t elapsed = now - alarm.countdown_start;

            remaining_ms = elapsed < COUNTDOWN_MS
                ? COUNTDOWN_MS - elapsed
                : 0;
        }

        fall_countdown_set(alarm.countdown, remaining_ms);

        if (alarm.countdown != countdown)
        {
            countdown = alarm.countdown;
            if (countdown)
            {
                event_log_add(EVENT_FALL_DETECTED);

                printf("Fall detected! Call is sent in %d s. "
                    "Hold the button to cancel.\n", COUNTDOWN_MS / 1000);
            }
            else if (alarm.status == FALL_STATUS_NONE)
            {
                event_log_add(EVENT_ALERT_CANCELLED);
            }
        }

        if (alarm.status != sent)
        {
            fall_status_t previous = sent;
            sent = alarm.status;

            if (sent == FALL_STATUS_MANUAL)
            {
                event_log_add(EVENT_MANUAL_HELP_REQUEST);
            }
            else if (sent == FALL_STATUS_NONE &&
                    previous != FALL_STATUS_NONE)
            {
                event_log_add(EVENT_ALERT_CANCELLED);
            }

            fall_status_set(sent);
            printf(sent == FALL_STATUS_NONE ? "Alarm cancelled.\n"
                                            : "EMERGENCY CALL SENT.\n");
        }

        /* Repeated, so it is visible if the serial monitor is opened late */
        if (now - last_address >= ADDRESS_PERIOD_MS)
        {
            last_address = now;
            web_server_print_address();
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
