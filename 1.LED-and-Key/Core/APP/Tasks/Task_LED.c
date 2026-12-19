#include "cmsis_os2.h"
#include "Types/LEDType.h"
#include "main.h"
#include "FreeRTOS.h"

void StartTask_LED(void *argument) {
    for (;;) {
        LEDMessage *message;
        osMessageQueueGet(LEDQueueHandle, &message, 0, osWaitForever);
        switch (message->color) {
            case LEDColor_Red:
                HAL_GPIO_WritePin(LEDR_GPIO_Port, LEDR_Pin, message->state ? GPIO_PIN_SET : GPIO_PIN_RESET);
                break;
            case LEDColor_Green:
                HAL_GPIO_WritePin(LEDG_GPIO_Port, LEDG_Pin, message->state ? GPIO_PIN_SET : GPIO_PIN_RESET);
                break;
        }
        vPortFree(message);
    }
}
