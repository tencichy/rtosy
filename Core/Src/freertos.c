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

#include "sai.h"
#include "ak4620a.h"
#include "audio_engine.h"
#include "menu.h"
#include "tim.h"
#include "eq.h"
#include "leds.h"

osThreadId_t menuHandle;
const osThreadAttr_t menu_attributes = {
  .name = "menu",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityLow,
};

osThreadId_t audioProcessingHandle;
const osThreadAttr_t audioProcessing_attributes = {
  .name = "audioProcessing",
  .stack_size = 1048 * 4,
  .priority = (osPriority_t) osPriorityRealtime,
};

osThreadId_t paramUpdateHandle;
const osThreadAttr_t paramUpdate_attributes = {
  .name = "paramUpdate",
  .stack_size = 512 * 4,
  .priority = (osPriority_t) osPriorityBelowNormal,
};

osThreadId_t ledTaskHandle;
const osThreadAttr_t ledTask_attributes = {
  .name = "ledTask",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityLow,
};

void startMenu(void *argument);
void startAudioProcessing(void *argument);
void startParamUpdate(void *argument);
void startLedTask(void *argument);

void MX_FREERTOS_Init(void);

void MX_FREERTOS_Init(void) {
  menuHandle = osThreadNew(startMenu, NULL, &menu_attributes);
  audioProcessingHandle = osThreadNew(startAudioProcessing, NULL, &audioProcessing_attributes);
  paramUpdateHandle = osThreadNew(startParamUpdate, NULL, &paramUpdate_attributes);
  ledTaskHandle = osThreadNew(startLedTask, NULL, &ledTask_attributes);
}

void startMenu(void *argument){
  osDelay(200);

  HAL_TIM_Encoder_Start(&htim2, TIM_CHANNEL_ALL);

  Menu_Init();

  uint16_t last_counter = (uint16_t)__HAL_TIM_GET_COUNTER(&htim2);
  int32_t encoder_accum = 0;

  uint8_t last_raw_button = 0;
  uint8_t stable_button = 0;
  uint8_t debounce_count = 0;

  for (;;) {
    uint16_t now = (uint16_t)__HAL_TIM_GET_COUNTER(&htim2);
    int16_t diff = (int16_t)(now - last_counter);

    if (diff != 0) {
      last_counter = now;

      encoder_accum += diff;

      while (encoder_accum >= 4) {
        Menu_Rotate(-1);
        encoder_accum -= 4;
      }

      while (encoder_accum <= -4) {
        Menu_Rotate(+1);
        encoder_accum += 4;
      }
    }

    uint8_t raw_button =
        (HAL_GPIO_ReadPin(ENC_SW_GPIO_Port, ENC_SW_Pin) == GPIO_PIN_RESET) ? 1 : 0;

    if (raw_button != last_raw_button) {
      last_raw_button = raw_button;
      debounce_count = 0;
    } else {
      if (debounce_count < 3) {
        debounce_count++;
      } else {
        if (raw_button != stable_button) {
          stable_button = raw_button;
          if (stable_button) {
            Menu_Click();
          }
        }
      }
    }

    Menu_Tick();

    osDelay(10);
  }
}

void startAudioProcessing(void *argument) {
  memset(tx_buffer, 0, sizeof(tx_buffer));
  memset(rx_buffer, 0, sizeof(rx_buffer));

  AudioEngine_Init();

  HAL_GPIO_WritePin(PDN_GPIO_Port, PDN_Pin, GPIO_PIN_RESET);
  osDelay(10);
  if (HAL_SAI_Receive_DMA(&hsai_BlockA1, (uint8_t*)rx_buffer, AUDIO_BUFFER_SIZE) != HAL_OK){
    Error_Handler();
  }
  if (HAL_SAI_Transmit_DMA(&hsai_BlockB1, (uint8_t*)tx_buffer, AUDIO_BUFFER_SIZE) != HAL_OK){
    Error_Handler();
  }
  osDelay(10);
  AK4620a_init();
  uint32_t notify_flags = 0;
  for(;;){
    xTaskNotifyWait(0, AUDIO_NOTIFY_HALF | AUDIO_NOTIFY_FULL, &notify_flags, portMAX_DELAY);
    if (notify_flags & AUDIO_NOTIFY_HALF){
      AudioEngine_ProcessBlock(&rx_buffer[0], &tx_buffer[0], AUDIO_HALF_BUFFER_SIZE);
    }
    if (notify_flags & AUDIO_NOTIFY_FULL){
      AudioEngine_ProcessBlock(&rx_buffer[AUDIO_HALF_BUFFER_SIZE], &tx_buffer[AUDIO_HALF_BUFFER_SIZE], AUDIO_HALF_BUFFER_SIZE);
    }
  }
}

void startParamUpdate(void *argument) {
  osDelay(300);

  for (;;) {
    uint32_t mask = Menu_GetDirtyBandMask();

    if (mask != 0) {
      for (uint8_t i = 0; i < EQ_BANDS; i++) {
        if (mask & (1UL << i)) {
          EqBandParams p = Menu_GetBandCopy(i);
          EQ_SetBand(i, p);
        }
      }
    }

    osDelay(20);
  }
}

void startLedTask(void *argument) {
  uint8_t clip_l_timer = 0;
  uint8_t clip_r_timer = 0;

  UI_Leds_Init();

  for (;;) {
    uint32_t flags = AudioEngine_GetAndClearClipFlags();

    if (flags & (AUDIO_CLIP_IN_L | AUDIO_CLIP_OUT_L)) {
      clip_l_timer = 8;
    }

    if (flags & (AUDIO_CLIP_IN_R | AUDIO_CLIP_OUT_R)) {
      clip_r_timer = 8;
    }

    uint8_t led_mask = 0;

    if (clip_l_timer > 0) {
      led_mask |= UI_LED_CLIP_L;
      clip_l_timer--;
    }

    if (clip_r_timer > 0) {
      led_mask |= UI_LED_CLIP_R;
      clip_r_timer--;
    }

    UI_Leds_WriteMask(led_mask);

    osDelay(20);
  }
}