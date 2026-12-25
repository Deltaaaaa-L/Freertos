/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <string.h>
#include "event_groups.h"
#include "usart.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/* 按键当前状态，不是事件位 */
#define KEY0_DOWN             (1U << 0)
#define KEY1_DOWN             (1U << 1)
#define KEY_BOTH_DOWN         (KEY0_DOWN | KEY1_DOWN)

/* 只有一个组合事件位 */
#define KEY_BOTH_EVENT        (1UL << 0)

/* 连续多少次采样一致才承认状态变化，约 3 × 10 ms */
#define KEY_DEBOUNCE_SAMPLES  3U
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */

/* USER CODE END Variables */
/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
    .name = "defaultTask",
    .stack_size = 128 * 4,
    .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for LEDTask */
osThreadId_t LEDTaskHandle;
const osThreadAttr_t LEDTask_attributes = {
    .name = "LEDTask",
    .stack_size = 128 * 4,
    .priority = (osPriority_t) osPriorityLow,
};
/* Definitions for KeyTask */
osThreadId_t KeyTaskHandle;
const osThreadAttr_t KeyTask_attributes = {
    .name = "KeyTask",
    .stack_size = 128 * 4,
    .priority = (osPriority_t) osPriorityLow,
};
/* Definitions for AppEvent */
osEventFlagsId_t AppEventHandle;
const osEventFlagsAttr_t AppEvent_attributes = {
    .name = "AppEvent"
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void *argument);

void StartLEDTask(void *argument);

void StartKeyTask(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
    /* USER CODE BEGIN Init */

    /* USER CODE END Init */

    /* USER CODE BEGIN RTOS_MUTEX */
    /* add mutexes, ... */
    /* USER CODE END RTOS_MUTEX */

    /* USER CODE BEGIN RTOS_SEMAPHORES */
    /* add semaphores, ... */
    /* USER CODE END RTOS_SEMAPHORES */

    /* USER CODE BEGIN RTOS_TIMERS */
    /* start timers, add new ones, ... */
    /* USER CODE END RTOS_TIMERS */

    /* USER CODE BEGIN RTOS_QUEUES */
    /* add queues, ... */
    /* USER CODE END RTOS_QUEUES */

    /* Create the thread(s) */
    /* creation of defaultTask */
    defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

    /* creation of LEDTask */
    LEDTaskHandle = osThreadNew(StartLEDTask, NULL, &LEDTask_attributes);

    /* creation of KeyTask */
    KeyTaskHandle = osThreadNew(StartKeyTask, NULL, &KeyTask_attributes);

    /* USER CODE BEGIN RTOS_THREADS */
    /* add threads, ... */
    /* USER CODE END RTOS_THREADS */

    /* Create the event(s) */
    /* creation of AppEvent */
    AppEventHandle = osEventFlagsNew(&AppEvent_attributes);

    /* USER CODE BEGIN RTOS_EVENTS */
    /* add events, ... */
    /* USER CODE END RTOS_EVENTS */
}

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument) {
    /* USER CODE BEGIN StartDefaultTask */
    /* Infinite loop */
    for (;;) {
        osDelay(1);
    }
    /* USER CODE END StartDefaultTask */
}

/* USER CODE BEGIN Header_StartLEDTask */
/**
* @brief Function implementing the LEDTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartLEDTask */
void StartLEDTask(void *argument) {
    /* USER CODE BEGIN StartLEDTask */
    EventBits_t event;

    for (;;) {
        event = xEventGroupWaitBits(AppEventHandle,
                                    KEY_BOTH_EVENT,
                                    pdTRUE,
                                    pdTRUE,
                                    portMAX_DELAY);

        if ((event & KEY_BOTH_EVENT) != 0U) {
            HAL_GPIO_TogglePin(GPIOE, GPIO_PIN_5);
        }
    }
    /* USER CODE END StartLEDTask */
}

/* USER CODE BEGIN Header_StartKeyTask */
/**
* @brief Function implementing the KeyTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartKeyTask */
void StartKeyTask(void *argument) {
    /* USER CODE BEGIN StartKeyTask */
    static const char msgKey0[] = "KEY0被按下\r\n";
    static const char msgKey1[] = "KEY1被按下\r\n";
    static const char msgBoth[] = "KEY0与KEY1都按下\r\n";

    uint8_t raw;
    uint8_t candidate = 0U; /* 正在确认的状态 */
    uint8_t stable = 0U; /* 已经确认的稳定状态 */
    uint8_t same_count = 0U; /* candidate 连续出现的次数 */

    for (;;) {
        /* 先完整读取两个按键的状态 */
        raw = 0U;
        if (HAL_GPIO_ReadPin(Key0_GPIO_Port, Key0_Pin) == GPIO_PIN_RESET) {
            raw |= KEY0_DOWN;
        }
        if (HAL_GPIO_ReadPin(Key1_GPIO_Port, Key1_Pin) == GPIO_PIN_RESET) {
            raw |= KEY1_DOWN;
        }

        /* 消抖 */
        if (raw == candidate) {
            if (same_count < KEY_DEBOUNCE_SAMPLES) {
                same_count++;
            }
        } else {
            candidate = raw;
            same_count = 1U;
        }

        /* 只有稳定状态真正变化时才处理 */
        if ((same_count >= KEY_DEBOUNCE_SAMPLES) &&
            (candidate != stable)) {
            uint8_t previous = stable;
            uint8_t newly_pressed;

            stable = candidate;

            /* 这一轮哪些键是从“未按下”变成了“按下” */
            newly_pressed = (uint8_t) (stable & (uint8_t) (~previous));

            /* 进入双键状态：只发一次组合事件 */
            if ((stable == KEY_BOTH_DOWN) &&
                (previous != KEY_BOTH_DOWN)) {
                xEventGroupSetBits(AppEventHandle, KEY_BOTH_EVENT);
            }

            /* 哪个键新按下，就打印哪个键 */
            if ((newly_pressed & KEY0_DOWN) != 0U) {
                HAL_UART_Transmit(&huart1, (const uint8_t *) msgKey0,
                                  (uint16_t) strlen(msgKey0), HAL_MAX_DELAY);
            }
            if ((newly_pressed & KEY1_DOWN) != 0U) {
                HAL_UART_Transmit(&huart1, (const uint8_t *) msgKey1,
                                  (uint16_t) strlen(msgKey1), HAL_MAX_DELAY);
            }

            /* 进入双键状态时打印一次组合日志 */
            if ((stable == KEY_BOTH_DOWN) &&
                (previous != KEY_BOTH_DOWN)) {
                HAL_UART_Transmit(&huart1, (const uint8_t *) msgBoth,
                                  (uint16_t) strlen(msgBoth), HAL_MAX_DELAY);
            }
        }

        osDelay(10);
    }
    /* USER CODE END StartKeyTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */
