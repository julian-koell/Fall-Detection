/* PC test, run from the repository root:
 * gcc -Wall -Ifall-detection/src tests/test_alarm_logic.c fall-detection/src/alarm_logic.c -o /tmp/t && /tmp/t
 */
#include <stdio.h>

#include "alarm_logic.h"

static alarm_logic_t a;
static uint32_t now = 0;
static int failures = 0, beeps = 0;
static bool buzzer = false;

static void run(bool button, uint32_t ms)
{
    for (uint32_t t = 0; t < ms; t += 10, now += 10)
    {
        bool on = alarm_logic_update(&a, false, button, now);
        if (on && !buzzer) beeps++;
        buzzer = on;
    }
}

static void fall(bool button)
{
    buzzer = alarm_logic_update(&a, true, button, now);
    if (buzzer) beeps++;
    now += 10;
}

static void check(const char *name, bool ok)
{
    printf("%s  %s\n", ok ? "PASS" : "FAIL", name);
    if (!ok) failures++;
}

static void reset(void)
{
    alarm_logic_init(&a);
    buzzer = false;
    beeps = 0;
}

int main(void)
{
    reset();
    for (int i = 0; i < 20; i++) { run(true, 10); run(false, 10); }
    check("bouncing contact is ignored", beeps == 0 && a.status == FALL_STATUS_NONE);

    reset(); run(true, 1000);
    check("buzzer on while holding", buzzer);
    run(false, 100);
    check("short press sends nothing", !buzzer && a.status == FALL_STATUS_NONE);

    reset(); run(true, 2000); run(true, 100); beeps = 0; run(true, 1000);
    check("2 s hold sends manual call", a.status == FALL_STATUS_MANUAL);
    check("confirmation is two beeps", beeps == 2 && !buzzer);
    run(true, 5000);
    check("keeping it held does not cancel", a.status == FALL_STATUS_MANUAL);
    run(false, 100); run(true, 2100); beeps = 0; run(true, 1000);
    check("second hold cancels", a.status == FALL_STATUS_NONE);
    check("cancel is two beeps", beeps == 2 && !buzzer);

    reset(); fall(false); run(false, 9900);
    check("500 ms pulses for 10 s", beeps == 10 && a.status == FALL_STATUS_NONE);
    run(false, 200);
    check("fall call sent after 10 s", a.status == FALL_STATUS_FALL && !buzzer);

    reset(); fall(false); run(false, 3000); run(true, 2100); run(false, 15000);
    check("hold cancels countdown", !a.countdown && a.status == FALL_STATUS_NONE);

    reset(); fall(false); run(false, 9000); run(true, 2100); run(false, 1000);
    check("late hold still cancels", a.status == FALL_STATUS_NONE);

    reset(); run(true, 1000); fall(true); run(true, 3000);
    check("held button cannot cancel a new fall", a.countdown);

    printf("%d failure(s)\n", failures);
    return failures != 0;
}
