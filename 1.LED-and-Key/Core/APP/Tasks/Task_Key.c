#include "cmsis_os2.h"
#include "main.h"
#include "FreeRTOS.h"
#include "Types/LEDType.h"
#include "TYPES/KeyType.h"
#include <stdlib.h>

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

static void Key_HandlePressed(Key *key) {
    LEDState next_state =
            (key->led_state == LEDState_Off) ? LEDState_On : LEDState_Off;

    LEDMessage *message = pvPortMalloc(sizeof(*message));
    if (message == NULL) {
        return;
    }

    message->color = key->led_color;
    message->state = next_state;

    if (osMessageQueuePut(LEDQueueHandle, &message, 0U, osWaitForever) != osOK) {
        vPortFree(message);
        return;
    }

    /* 入队成功后，消息由 LED 任务释放 */
    key->led_state = next_state;
}

void StartTask_Key(void *argument) {

    for (;;) {

        uint32_t events = Key_Scan();

        for (uint32_t i = 0U; i < KEY_COUNT; i++) {
            if ((events & ((uint32_t) 1U << i)) != 0U) {
                Key_HandlePressed(&keys[i]);
            }
        }

        osDelay(KEY_CHECK_INTERVAL_MS);
    }
}

