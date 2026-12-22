#include "cmsis_os2.h"
#include "main.h"
#include "FreeRTOS.h"
#include "Types/LEDType.h"
#include "TYPES/KeyType.h"














#include <stdlib.h>
#include <string.h>

#include "usart.h"

/*
 * 扫描全部按键。
 * 返回值的第 i 位为 1，表示第 i 个按键刚刚被按下了一次。
 */
static uint32_t Key_Scan(void) {
    uint32_t events = 0U;

    for (uint32_t i = 0U; i < KEY_COUNT; i++) {
        Key *key = &keys[i];

        uint8_t is_pressed =
                (HAL_GPIO_ReadPin(key->port, key->pin) == GPIO_PIN_RESET);

        if (!key->pressed) {
            if (is_pressed) {
                key->pressed = 1U;
                key->release_count = 0U;
                events |= ((uint32_t) 1U << i);
            }
        } else if (is_pressed) {
            /* 还按着，清零松开计数，不重复触发 */
            key->release_count = 0U;
        } else {
            /* 采到高电平，累计松开次数 */
            key->release_count++;

            if (key->release_count >= KEY_RELEASE_COUNT) {
                key->pressed = 0U;
                key->release_count = 0U;
            }
        }
    }

    return events;
}

static LEDState Key_GetLedState(LEDColor color) {
    GPIO_PinState level = (color == LEDColor_Red)
                              ? HAL_GPIO_ReadPin(LEDR_GPIO_Port, LEDR_Pin)
                              : HAL_GPIO_ReadPin(LEDG_GPIO_Port, LEDG_Pin);

    /* 低电平点亮：RESET 表示亮，SET 表示灭 */
    return (level == GPIO_PIN_RESET) ? LEDState_On : LEDState_Off;
}

static void Key_HandlePressed(Key *key) {
    LEDState next_state = (Key_GetLedState(key->led_color) == LEDState_On)
                              ? LEDState_Off
                              : LEDState_On;

    LEDMessage *message = pvPortMalloc(sizeof(*message));
    if (message == NULL) {
        return;
    }

    message->color = key->led_color;
    message->state = next_state;

    if (osMessageQueuePut(LEDQueueHandle, &message, 0U, osWaitForever) != osOK) {
        vPortFree(message);
    }
}

void StartKeyTask(void *argument) {
    char message[50] = "获取到信号量\r\n";

    for (;;) {
        osSemaphoreAcquire(KeySemaphoreHandle, osWaitForever);

        HAL_UART_Transmit(&huart1, message, strlen(message), HAL_MAX_DELAY);

        /* 等按键抖动稳定 */
        osDelay(20U);

        /* 按住期间持续扫描，直到两个按键都松开 */
        do {
            uint32_t events = Key_Scan();

            for (uint32_t i = 0U; i < KEY_COUNT; i++) {
                if ((events & ((uint32_t) 1U << i)) != 0U) {
                    Key_HandlePressed(&keys[i]);
                }
            }

            osDelay(KEY_CHECK_INTERVAL_MS);
        } while (keys[KEY_ID_KEY0].pressed || keys[KEY_ID_KEY1].pressed);
    }
}
