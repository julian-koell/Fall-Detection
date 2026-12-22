#include <stdbool.h>
#include <stdint.h>

#ifndef FALL_STATUS_H
#define FALL_STATUS_H

/* The emergency call shown on the website */
typedef enum
{
    FALL_STATUS_NONE,
    FALL_STATUS_FALL,
    FALL_STATUS_MANUAL
} fall_status_t;

void fall_status_set(fall_status_t status);
fall_status_t fall_status_get(void);
void fall_countdown_set(bool active, uint32_t remaining_ms);
void fall_countdown_get(bool *active, uint32_t *remaining_ms);

#endif
