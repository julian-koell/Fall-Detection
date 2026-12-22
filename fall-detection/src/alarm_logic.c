#include <string.h>

#include "alarm_logic.h"

void alarm_logic_init(alarm_logic_t *a)
{
    memset(a, 0, sizeof(*a));
    a->status = FALL_STATUS_NONE;
}

static void confirm(alarm_logic_t *a, uint32_t now)
{
    a->press_used = true;
    a->confirming = true;
    a->confirm_start = now;
}

bool alarm_logic_update(alarm_logic_t *a, bool fall, bool button_down,
                        uint32_t now)
{
    /* Debouncing: accept a new level only after it was stable */
    if (button_down != a->raw)
    {
        a->raw = button_down;
        a->raw_change = now;
    }
    else if (a->raw != a->pressed && now - a->raw_change >= DEBOUNCE_MS)
    {
        a->pressed = a->raw;

        if (a->pressed)
        {
            a->press_start = now;
            a->press_used = false;
        }
    }

    if (fall && !a->countdown && a->status == FALL_STATUS_NONE)
    {
        a->countdown = true;
        a->countdown_start = now;
        /* A button already held must not cancel this new fall */
        a->press_used = a->pressed;
    }

    bool holding = a->pressed && !a->press_used;

    if (holding && now - a->press_start >= HOLD_MS)
    {
        if (a->countdown || a->status != FALL_STATUS_NONE)
        {
            a->countdown = false;                 /* cancel */
            a->status = FALL_STATUS_NONE;
        }
        else
        {
            a->status = FALL_STATUS_MANUAL;       /* manual call */
        }

        confirm(a, now);
        holding = false;
    }

    /* While the button is held, the user may still be cancelling */
    if (a->countdown && !holding && now - a->countdown_start >= COUNTDOWN_MS)
    {
        a->countdown = false;
        a->status = FALL_STATUS_FALL;
    }

    if (a->confirming)
    {
        uint32_t t = now - a->confirm_start;

        if (t >= 500)
            a->confirming = false;
        else                                      /* pause, beep, pause, beep */
            return (t >= 200 && t < 300) || t >= 400;
    }

    if (holding)
        return true;

    if (a->countdown)
        return ((now - a->countdown_start) / PULSE_MS) % 2 == 0;

    return false;
}
