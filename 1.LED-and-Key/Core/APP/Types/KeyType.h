#ifndef INC_1_LED_AND_KEY_KEYTYPE_H
#define INC_1_LED_AND_KEY_KEYTYPE_H

#include "main.h"
#include "Types/LEDType.h"

/* 定义常量 */
#define KEY_CHECK_INTERVAL_MS 10U
#define KEY_RELEASE_COUNT     2U

#define KEY_COUNT   2U
#define KEY_ID_KEY0 0U
#define KEY_ID_KEY1 1U

/* 定义 Key 类型 */
typedef struct {
    GPIO_TypeDef *port;
    uint16_t pin;

    LEDColor led_color;
    LEDState led_state;

    uint8_t pressed;
    uint8_t release_count;
} Key;

/* 创建数组 */
static Key keys[KEY_COUNT] = {
    [KEY_ID_KEY0] = {
        .port = Key0_GPIO_Port,
        .pin = Key0_Pin,
        .led_color = LEDColor_Green,
        .led_state = LEDState_Off,
    },
    [KEY_ID_KEY1] = {
        .port = Key1_GPIO_Port,
        .pin = Key1_Pin,
        .led_color = LEDColor_Red,
        .led_state = LEDState_Off,
    },
};

#endif //INC_1_LED_AND_KEY_KEYTYPE_H
