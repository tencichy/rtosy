/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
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
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f4xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define B1_Pin GPIO_PIN_13
#define B1_GPIO_Port GPIOC
#define B1_EXTI_IRQn EXTI15_10_IRQn
#define MCLK_Pin GPIO_PIN_0
#define MCLK_GPIO_Port GPIOC
#define SDTO_Pin GPIO_PIN_1
#define SDTO_GPIO_Port GPIOC
#define HC595_DS_Pin GPIO_PIN_0
#define HC595_DS_GPIO_Port GPIOB
#define HC595_CLK_Pin GPIO_PIN_15
#define HC595_CLK_GPIO_Port GPIOA
#define ENC_CLK_Pin GPIO_PIN_0
#define ENC_CLK_GPIO_Port GPIOA
#define ENC_DT_Pin GPIO_PIN_1
#define ENC_DT_GPIO_Port GPIOA
#define LD2_Pin GPIO_PIN_5
#define LD2_GPIO_Port GPIOA
#define CCLK_Pin GPIO_PIN_6
#define CCLK_GPIO_Port GPIOA
#define CSN_Pin GPIO_PIN_7
#define CSN_GPIO_Port GPIOA
#define HC595_LATCH_Pin GPIO_PIN_2
#define HC595_LATCH_GPIO_Port GPIOC
#define BICK_Pin GPIO_PIN_12
#define BICK_GPIO_Port GPIOB
#define LCD_6_Pin GPIO_PIN_13
#define LCD_6_GPIO_Port GPIOB
#define PDN_Pin GPIO_PIN_7
#define PDN_GPIO_Port GPIOC
#define LCD_D7_Pin GPIO_PIN_8
#define LCD_D7_GPIO_Port GPIOA
#define SDTI_Pin GPIO_PIN_9
#define SDTI_GPIO_Port GPIOA
#define LCD_RS_Pin GPIO_PIN_10
#define LCD_RS_GPIO_Port GPIOA
#define TMS_Pin GPIO_PIN_13
#define TMS_GPIO_Port GPIOA
#define TCK_Pin GPIO_PIN_14
#define TCK_GPIO_Port GPIOA
#define HC595_OE_Pin GPIO_PIN_3
#define HC595_OE_GPIO_Port GPIOC
#define ENC_SW_Pin GPIO_PIN_11
#define ENC_SW_GPIO_Port GPIOC
#define ENC_SW_EXTI_IRQn EXTI15_10_IRQn
#define SWO_Pin GPIO_PIN_3
#define SWO_GPIO_Port GPIOB
#define LCD_D5_Pin GPIO_PIN_4
#define LCD_D5_GPIO_Port GPIOB
#define LCD_D4_Pin GPIO_PIN_5
#define LCD_D4_GPIO_Port GPIOB
#define LCD_EN_Pin GPIO_PIN_6
#define LCD_EN_GPIO_Port GPIOB
#define CDTI_Pin GPIO_PIN_8
#define CDTI_GPIO_Port GPIOB
#define LRCK_Pin GPIO_PIN_9
#define LRCK_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
