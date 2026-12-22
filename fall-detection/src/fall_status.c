
#include "FreeRTOS.h"
#include "task.h"

#include "fall_status.h"

static fall_status_t current = FALL_STATUS_NONE;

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
