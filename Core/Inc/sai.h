/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    sai.h
  * @brief   This file contains all the function prototypes for
  *          the sai.c file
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
/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __SAI_H__
#define __SAI_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

extern SAI_HandleTypeDef hsai_BlockA1;

extern SAI_HandleTypeDef hsai_BlockB1;

/* USER CODE BEGIN Private defines */
#define AUDIO_CHANNEL_BUFFER_SIZE 256
#define AUDIO_CHANNELS 2

#define AUDIO_BUFFER_SIZE (AUDIO_CHANNEL_BUFFER_SIZE*AUDIO_CHANNELS)
#define AUDIO_HALF_BUFFER_SIZE (AUDIO_BUFFER_SIZE/2)

#define AUDIO_NOTIFY_HALF   (1UL << 0)
#define AUDIO_NOTIFY_FULL   (1UL << 1)
/* USER CODE END Private defines */

void MX_SAI1_Init(void);

/* USER CODE BEGIN Prototypes */
extern int32_t rx_buffer[AUDIO_BUFFER_SIZE];
extern int32_t tx_buffer[AUDIO_BUFFER_SIZE];

  void Audio_FillTestToneBuffer(void);
/* USER CODE END Prototypes */

#ifdef __cplusplus
}
#endif

#endif /* __SAI_H__ */

