#ifndef EVENT_LOG_H
#define EVENT_LOG_H
#include <stddef.h>

typedef enum {
    EVENT_FALL_DETECTED,
    EVENT_ALERT_CANCELLED,
    EVENT_MANUAL_HELP_REQUEST
} event_type_t;

void event_log_add(event_type_t type);
/* Returns JSON bytes written, excluding NUL; 0 if buffer too small. */
size_t event_log_json(char *buffer, size_t capacity);
#endif
