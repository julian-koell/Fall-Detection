#include "FreeRTOS.h"
#include "task.h"

/* Stack overflow hook */
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;
    (void)pcTaskName;

    taskDISABLE_INTERRUPTS();

    for (;;)
    {
    }
}

/* Idle task memory */
static StaticTask_t xIdleTaskTCB;
static StackType_t uxIdleTaskStack[configMINIMAL_STACK_SIZE];

void vApplicationGetIdleTaskMemory(
    StaticTask_t **ppxIdleTaskTCB,
    StackType_t **ppxIdleTaskStack,
    configSTACK_DEPTH_TYPE *pulIdleTaskStackSize)
{
    *ppxIdleTaskTCB = &xIdleTaskTCB;
    *ppxIdleTaskStack = uxIdleTaskStack;
    *pulIdleTaskStackSize = configMINIMAL_STACK_SIZE;
}


/* Passive idle task memory (SMP) */
static StaticTask_t xPassiveIdleTaskTCB[configNUMBER_OF_CORES];
static StackType_t uxPassiveIdleTaskStack[configNUMBER_OF_CORES][configMINIMAL_STACK_SIZE];

void vApplicationGetPassiveIdleTaskMemory(
    StaticTask_t **ppxIdleTaskTCBBuffer,
    StackType_t **ppxIdleTaskStackBuffer,
    StackType_t *pulIdleTaskStackSize,
    BaseType_t xPassiveIdleTaskIndex)
{
    *ppxIdleTaskTCBBuffer = &xPassiveIdleTaskTCB[xPassiveIdleTaskIndex];
    *ppxIdleTaskStackBuffer = uxPassiveIdleTaskStack[xPassiveIdleTaskIndex];
    *pulIdleTaskStackSize = configMINIMAL_STACK_SIZE;
}

/* Timer task memory */
static StaticTask_t xTimerTaskTCB;
static StackType_t uxTimerTaskStack[configTIMER_TASK_STACK_DEPTH];

void vApplicationGetTimerTaskMemory(
    StaticTask_t **ppxTimerTaskTCB,
    StackType_t **ppxTimerTaskStack,
    configSTACK_DEPTH_TYPE *pulTimerTaskStackSize)
{
    *ppxTimerTaskTCB = &xTimerTaskTCB;
    *ppxTimerTaskStack = uxTimerTaskStack;
    *pulTimerTaskStackSize = configTIMER_TASK_STACK_DEPTH;
}