
#include "FreeRTOS.h"
#include "task.h"

#include "fall_status.h"

static fall_status_t current = FALL_STATUS_NONE;
static bool countdown_active = false;
static uint32_t countdown_remaining_ms = 0;

void fall_status_set(fall_status_t status)
{
    taskENTER_CRITICAL();
    current = status;
    taskEXIT_CRITICAL();
}

fall_status_t fall_status_get(void)
{
    fall_status_t result;

    taskENTER_CRITICAL();
    result = current;
    taskEXIT_CRITICAL();

    return result;
}

void fall_countdown_set(bool active, uint32_t remaining_ms)
{
    taskENTER_CRITICAL();

    countdown_active = active;
    countdown_remaining_ms = active ? remaining_ms : 0;

    taskEXIT_CRITICAL();
}

void fall_countdown_get(bool *active, uint32_t *remaining_ms)
{
    taskENTER_CRITICAL();

    *active = countdown_active;
    *remaining_ms = countdown_remaining_ms;

    taskEXIT_CRITICAL();
}