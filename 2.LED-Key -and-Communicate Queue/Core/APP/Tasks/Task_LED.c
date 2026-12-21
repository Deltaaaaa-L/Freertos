#include "cmsis_os2.h"
#include "Types/LEDType.h"
#include "main.h"
#include "FreeRTOS.h"

/* LEDs are active-low: RESET lights the LED, SET turns it off. */
void StartLEDTask(void *argument) {
    for (;;) {
        LEDMessage *message;
        osMessageQueueGet(LEDQueueHandle, &message, 0, osWaitForever);
        switch (message->color) {
            case LEDColor_Red:
                HAL_GPIO_WritePin(LEDR_GPIO_Port, LEDR_Pin, message->state ? GPIO_PIN_RESET : GPIO_PIN_SET);
                break;
            case LEDColor_Green:
                HAL_GPIO_WritePin(LEDG_GPIO_Port, LEDG_Pin, message->state ? GPIO_PIN_RESET : GPIO_PIN_SET);
                break;
        }
        vPortFree(message);
    }
}
