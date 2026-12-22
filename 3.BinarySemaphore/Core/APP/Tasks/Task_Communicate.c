#include "cmsis_os2.h"
#include "FreeRTOS.h"
#include "usart.h"
#include "Types/LEDType.h"

#define COMMAND_HEADER      0xAAU
#define COMMAND_MIN_LENGTH  5U

void StartCommunicateTask(void *argument) {

    UART1_Receive_Start();

    uint8_t receive;
    uint8_t command[30];
    uint8_t commandIndex = 0U;
    uint8_t commandLength = 0U;

    for (;;) {
        if (osMessageQueueGet(CommunicationQueueHandle, &receive,
                              0U, osWaitForever) != osOK) {
            continue;
        }

        if (commandIndex == 0U) {
            /* 找包头 */
            if (receive == COMMAND_HEADER) {
                command[commandIndex++] = receive;
            }
        } else if (commandIndex == 1U) {
            /* 读总长度 */
            /* 帧：0xAA + 总长度 + (颜色,状态)×n + 校验和
               总长度必须为奇数且至少 5 */
            if ((receive < COMMAND_MIN_LENGTH) ||
                (receive > sizeof(command)) ||
                ((receive & 1U) == 0U)) {
                commandIndex = 0U;
                continue;
            }
            commandLength = receive;
            command[commandIndex++] = receive;
        } else {
            /* 收负载和校验字节 */
            command[commandIndex++] = receive;

            if (commandIndex == commandLength) {
                uint8_t checksum = 0U;
                for (uint8_t i = 0U; i < commandLength - 1U; i++) {
                    checksum += command[i];
                }

                if (checksum == command[commandLength - 1U]) {
                    for (uint8_t i = 2U; i < commandLength - 2U; i += 2U) {
                        uint8_t color = command[i];
                        uint8_t state = command[i + 1U];

                        if (((color != (uint8_t) LEDColor_Red) &&
                             (color != (uint8_t) LEDColor_Green)) ||
                            ((state != (uint8_t) LEDState_Off) &&
                             (state != (uint8_t) LEDState_On))) {
                            continue;
                        }

                        LEDMessage *message = pvPortMalloc(sizeof(*message));
                        if (message == NULL) {
                            continue;
                        }

                        message->color = (LEDColor) color;
                        message->state = (LEDState) state;

                        if (osMessageQueuePut(LEDQueueHandle, &message,
                                              0U, osWaitForever) != osOK) {
                            vPortFree(message);
                            continue;
                        }
                    }
                }

                commandIndex = 0U;
                commandLength = 0U;
            }
        }
    }
}
