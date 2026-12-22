
#include "FreeRTOS.h"
#include "task.h"

#include "fall_status.h"

static bool fall_detected = false;

void fall_status_set(bool detected)
{
    taskENTER_CRITICAL();
    fall_detected = detected;
    taskEXIT_CRITICAL();
}

bool fall_status_get(void)
{
    bool result;

    taskENTER_CRITICAL();
    result = fall_detected;
    taskEXIT_CRITICAL();

    return result;
}
