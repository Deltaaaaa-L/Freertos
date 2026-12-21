#include "cmsis_os2.h"

void StartCommunicateTask(void *argument)
{
    for (;;)
    {
        osDelay(10);
    }
}
