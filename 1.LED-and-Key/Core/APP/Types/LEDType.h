//
// Created by Delta on 2026/12/18.
//

#ifndef INC_1_LED_AND_KEY_LEDTYPE_H
#define INC_1_LED_AND_KEY_LEDTYPE_H

typedef enum {
    LEDColor_Red = 1,
    LEDColor_Green = 2,
  } LEDColor;

typedef enum {
    LEDState_Off = 0,
    LEDState_On = 1,
  } LEDState;

typedef struct {
    LEDColor color;
    LEDState state;
} LEDMessage;

#endif //INC_1_LED_AND_KEY_LEDTYPE_H
