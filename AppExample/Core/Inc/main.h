/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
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
#include "stm32h7xx_hal.h"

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
#define LED3_Pin GPIO_PIN_3
#define LED3_GPIO_Port GPIOE
#define TP_RST_Pin GPIO_PIN_4
#define TP_RST_GPIO_Port GPIOE
#define TP_INT_Pin GPIO_PIN_5
#define TP_INT_GPIO_Port GPIOE
#define RCLK_Pin GPIO_PIN_6
#define RCLK_GPIO_Port GPIOE
#define WIFI_RESET_Pin GPIO_PIN_9
#define WIFI_RESET_GPIO_Port GPIOE
#define WIFI_WAKEUP_Pin GPIO_PIN_10
#define WIFI_WAKEUP_GPIO_Port GPIOE
#define SRCLR_Pin GPIO_PIN_8
#define SRCLR_GPIO_Port GPIOD
#define SRCLK_Pin GPIO_PIN_14
#define SRCLK_GPIO_Port GPIOD
#define SER_Pin GPIO_PIN_15
#define SER_GPIO_Port GPIOD
#define SPI_CS_Pin GPIO_PIN_15
#define SPI_CS_GPIO_Port GPIOA
#define SD_DET_Pin GPIO_PIN_5
#define SD_DET_GPIO_Port GPIOB
#define PWM_BACKLIGHT_Pin GPIO_PIN_7
#define PWM_BACKLIGHT_GPIO_Port GPIOB
#define LED1_Pin GPIO_PIN_0
#define LED1_GPIO_Port GPIOE
#define LED2_Pin GPIO_PIN_1
#define LED2_GPIO_Port GPIOE

/* USER CODE BEGIN Private defines */
#define 	LCD_GetXSize() 			480
#define  	LCD_GetYSize() 			272
/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
