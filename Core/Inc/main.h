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
#include "stm32f4xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
// Pin Definitions
#define PIR_SENSOR_PIN              GPIO_PIN_0   // PA0 - EXTI0
#define ULTRASONIC_TRIG_PIN         GPIO_PIN_5   // PA5 - GPIO Output
#define ULTRASONIC_ECHO_PIN         GPIO_PIN_6   // PA6 - TIM1_CH1 (Timer Input)
#define LED_ALERT_PIN               GPIO_PIN_13   // PA7 - GPIO Output
#define BUZZER_PIN                  GPIO_PIN_15   // PA8 - GPIO Output
#define OLED_SCL_PIN                GPIO_PIN_6   // PB6 - I2C1_SCL
#define OLED_SDA_PIN                GPIO_PIN_7   // PB7 - I2C1_SDA

// Port Definitions
#define PIR_SENSOR_PORT             GPIOA
#define ULTRASONIC_TRIG_PORT        GPIOA
#define ULTRASONIC_ECHO_PORT        GPIOA
#define LED_ALERT_PORT              GPIOD
#define BUZZER_PORT                 GPIOD
#define OLED_PORT                   GPIOB

// Distance Thresholds (cm)
#define PROXIMITY_WARNING_CM        100
#define PROXIMITY_CRITICAL_CM       50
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

void HAL_TIM_MspPostInit(TIM_HandleTypeDef *htim);

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define Ultrasonic_TRIG_Pin GPIO_PIN_5
#define Ultrasonic_TRIG_GPIO_Port GPIOA

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
