#include "cmsis_os2.h"
#include "main.h"
#include "FreeRTOS.h"
#include "Types/LEDType.h"

#include <stdlib.h>

#define IS_KEY_PRESSED() (HAL_GPIO_ReadPin(Key1_GPIO_Port, Key1_Pin) == GPIO_PIN_RESET)
// 按键检测间隔（ms）
#define KEY_CHECK_INTERVAL 10
// 连续检测到高电平的次数，确认松开后才允许下一次触发
#define KEY_RELEASE_COUNT 2

uint8_t isKey1Clicked(void) {
    static uint8_t pressed = 0; // 本次按下是否已上报
    static uint8_t release_count = 0; // 连续检测到释放的次数

    if (!pressed) {
        if (IS_KEY_PRESSED()) {
            pressed = 1; // 首次采样到低电平就上报，短按也不会漏
            release_count = 0;
            return 1;
        }
        return 0;
    }

    if (IS_KEY_PRESSED()) {
        release_count = 0; // 还按着，忽略抖动，不重复触发
    } else {
        release_count++;
        if (release_count >= KEY_RELEASE_COUNT) {
            pressed = 0; // 稳定松开，允许下一次按下
            release_count = 0;
        }
    }

    return 0;
}

void StartTask_Key(void *argument) {
    LEDState state = LEDState_Off;
    for (;;) {
        if (isKey1Clicked()) {
            state = !state;
            LEDMessage *message = pvPortMalloc(sizeof(LEDMessage));
            message->color = LEDColor_Red;
            message->state = state;
            osMessageQueuePut(LEDQueueHandle, (&message), 0, osWaitForever);
        }
        osDelay(KEY_CHECK_INTERVAL);
    }
}
