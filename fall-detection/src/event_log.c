#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "FreeRTOS.h"
#include "task.h"
#include "event_log.h"

#define EVENT_CAPACITY 16

typedef struct { uint32_t uptime_s; event_type_t type; } event_t;
static event_t events[EVENT_CAPACITY];
static unsigned next_index = 0;
static unsigned count = 0;

static const char *event_name(event_type_t type) {
    switch (type) {
        case EVENT_FALL_DETECTED: return "Fall Detected";
        case EVENT_ALERT_CANCELLED: return "Alert Cancelled";
        case EVENT_MANUAL_HELP_REQUEST: return "Manual Help Request";
        default: return "Unknown";
    }
}

void event_log_add(event_type_t type) {
    uint32_t now = (uint32_t)(xTaskGetTickCount() / configTICK_RATE_HZ);
    taskENTER_CRITICAL();
    events[next_index] = (event_t){now, type};
    next_index = (next_index + 1) % EVENT_CAPACITY;
    if (count < EVENT_CAPACITY) ++count;
    taskEXIT_CRITICAL();
}

size_t event_log_json(char *buffer, size_t capacity) {
    event_t snapshot[EVENT_CAPACITY];
    unsigned n, first;
    taskENTER_CRITICAL();
    n = count;
    first = (next_index + EVENT_CAPACITY - n) % EVENT_CAPACITY;
    for (unsigned i = 0; i < n; ++i)
        snapshot[i] = events[(first + i) % EVENT_CAPACITY];
    taskEXIT_CRITICAL();

    size_t used = 0;
    if (capacity < 14) return 0;
    memcpy(buffer, "{\"events\":[", 11);
    used = 11;
    for (unsigned i = 0; i < n; ++i) {
        int written = snprintf(buffer + used, capacity - used,
            "%s{\"uptime_s\":%lu,\"type\":\"%s\"}",
            i ? "," : "", (unsigned long)snapshot[i].uptime_s,
            event_name(snapshot[i].type));
        if (written < 0 || (size_t)written >= capacity - used) return 0;
        used += (size_t)written;
    }
    if (capacity - used < 3) return 0;
    buffer[used++] = ']';
    buffer[used++] = '}';
    buffer[used] = '\0';
    return used;
}
