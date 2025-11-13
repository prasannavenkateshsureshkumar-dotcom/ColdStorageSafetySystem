/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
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
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "ssd1306.h"
#include "ssd1306_fonts.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
// Distance thresholds (in cm)
#define PROXIMITY_WARNING_THRESHOLD_CM      100
#define PROXIMITY_CRITICAL_THRESHOLD_CM     50
#define SENSOR_READ_INTERVAL_MS             100
#define MOTION_LOCKOUT_TIME_MS              2000  // PIR lockout period

#define RCC_AHB1ENR (*(volatile unsigned int *)0x40023830)

#define TRIG_PIN GPIO_PIN_5
#define TRIG_PORT GPIOA

#define ECHO_PIN GPIO_PIN_6
#define ECHO_PORT GPIOA

#define CALIBRATION_FACTOR 0.87f

#define PUSH_BUTTON_PORT GPIOA
#define PUSH_BUTTON_PIN  GPIO_PIN_2

#define LED_PORT GPIOD
#define LED_PIN GPIO_PIN_13

#define BUZZER_PORT GPIOD
#define BUZZER_PIN GPIO_PIN_15

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c1;

TIM_HandleTypeDef htim2;
TIM_HandleTypeDef htim6;

/* USER CODE BEGIN PV */
// Ultrasonic sensor variables
volatile uint16_t echo_start = 0;
volatile uint16_t echo_end = 0;
volatile uint8_t capture_flag = 0;
volatile float measured_distance = 0.0f;

// PIR motion detection variables
volatile uint8_t motion_detected = 0;
volatile uint32_t motion_timestamp = 0;

volatile uint32_t prevDistance = 0;
volatile uint8_t prevMotion = 0;
volatile uint8_t motion;
volatile uint32_t distance;
volatile uint32_t time_us;

volatile uint8_t delta;

volatile uint32_t tstart;
volatile uint32_t startTick;
volatile uint32_t timeout_ms;
volatile uint32_t tend;

char initText0[] = "Cold Storage";
char initText1[] = "Safety System";
char initText2[] = "Initialization";
char initText3[] = "Completed";;
char * line0 = "Sensor Monitor";
char line1[20];
char line2[20];
char intrusion[] = "Movement Detected";
char doorTitle[] = "Door";
char doorOpened[] = "Opened";
char doorClosed[] = "Closed";

typedef enum
{
  CLOSED = 0,
  OPEN
}DoorState_t;

volatile DoorState_t doorState = CLOSED;
volatile GPIO_PinState pushButton;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
static void MX_TIM6_Init(void);
static void MX_TIM2_Init(void);
/* USER CODE BEGIN PFP */
// Sensor functions
void Ultrasonic_Trigger(void);
float Get_Distance(void);

// Output control functions
void LED_ON(void);
void LED_OFF(void);
void LED_Toggle(void);
void LED_Blink(uint8_t frequency_hz, uint16_t duration_ms);

void Buzzer_ON(void);
void Buzzer_OFF(void);
void Buzzer_Toggle(void);
void Buzzer_Beep(uint16_t duration_ms);

void openDoor(void);
void closeDoor(void);
void BuzzerON(void);
void BuzzerOFF(void);
void LedON(void);
void LedOFF(void);
void OLEDStart(void);
void OLEDDoorStatus(void);
void getDistance(void);
void isMovement(void);
void Servo_SetAngle(uint8_t angle);


void UpdateOLED(void);
void AlertOLED(void);

void delay_us(uint16_t us)
{
  __HAL_TIM_SET_COUNTER(&htim6, 0);
  while (__HAL_TIM_GET_COUNTER(&htim6) < us);
}
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_I2C1_Init();
  MX_TIM6_Init();
  MX_TIM2_Init();
  /* USER CODE BEGIN 2 */
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2);
  ssd1306_Init();

  OLEDStart();
  openDoor();
  doorState = OPEN;

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
	pushButton = HAL_GPIO_ReadPin(PUSH_BUTTON_PORT, PUSH_BUTTON_PIN);
	OLEDButton();
	if ( pushButton == GPIO_PIN_SET) // Button pressed
	{
	  // If Door is Open, Close it, Vice Versa
	  if (doorState == OPEN)
	  {
		  closeDoor();
		  OLEDDoorStatus();
	  }
	  else if (doorState == CLOSED)
	  {
		  openDoor();
		  OLEDDoorStatus();
	  }
	}
	else if (doorState==CLOSED)
	{
		// Read cold storage room environment
		getDistance();
		isMovement();
		// Update sensor parameters in OLED
		UpdateOLED();

		if (prevDistance>distance) delta = prevDistance - distance;
		else if (prevDistance<distance) delta = distance - prevDistance;

		if ( ( (delta>15) || (motion != prevMotion) ) && (prevDistance!=0) )
		{
			AlertOLED();
			LedON();
			BuzzerON();
            openDoor();
            OLEDDoorStatus();
            BuzzerOFF();
            LedOFF();
		}
		prevDistance = distance;
		prevMotion = motion;
	}
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 84;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 100000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief TIM2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM2_Init(void)
{

  /* USER CODE BEGIN TIM2_Init 0 */

  /* USER CODE END TIM2_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};

  /* USER CODE BEGIN TIM2_Init 1 */

  /* USER CODE END TIM2_Init 1 */
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 83;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 19999;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 1500;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim2, &sConfigOC, TIM_CHANNEL_2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM2_Init 2 */

  /* USER CODE END TIM2_Init 2 */
  HAL_TIM_MspPostInit(&htim2);

}

/**
  * @brief TIM6 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM6_Init(void)
{

  /* USER CODE BEGIN TIM6_Init 0 */

  /* USER CODE END TIM6_Init 0 */

  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM6_Init 1 */

  /* USER CODE END TIM6_Init 1 */
  htim6.Instance = TIM6;
  htim6.Init.Prescaler = 83;
  htim6.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim6.Init.Period = 65535;
  htim6.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim6) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim6, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM6_Init 2 */
  HAL_TIM_Base_Start(&htim6);
  /* USER CODE END TIM6_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(Ultrasonic_TRIG_GPIO_Port, Ultrasonic_TRIG_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOD, GPIO_PIN_13|GPIO_PIN_15, GPIO_PIN_RESET);

  /*Configure GPIO pin : PA0 */
  GPIO_InitStruct.Pin = GPIO_PIN_0;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : PA2 PA6 */
  GPIO_InitStruct.Pin = GPIO_PIN_2|GPIO_PIN_6;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : Ultrasonic_TRIG_Pin */
  GPIO_InitStruct.Pin = Ultrasonic_TRIG_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(Ultrasonic_TRIG_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : PD13 PD15 */
  GPIO_InitStruct.Pin = GPIO_PIN_13|GPIO_PIN_15;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */


// ============================================================================
// SENSOR FUNCTIONS
// ============================================================================
/* Function to set servo angle (0 to 180) */
void Servo_SetAngle(uint8_t angle)
{
  uint16_t min_pulse = 500;   // 1ms (for 20ms period = 1000 steps)
  uint16_t max_pulse = 2500;  // 2ms
  uint16_t value = min_pulse + ((max_pulse - min_pulse) * angle) / 180;
  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, value);
}

void UpdateOLED(void)
{
	ssd1306_Fill(0x0);
	ssd1306_SetCursor(5,5);
	ssd1306_WriteString(line0, Font_7x10,0x1);
	ssd1306_SetCursor(5,20);
	sprintf(line1,"Distance:%lu %lu",distance, prevDistance);
	ssd1306_WriteString(line1, Font_7x10,0x1);
	ssd1306_SetCursor(5,35);
	sprintf(line2,"Movement:%u %u",motion, prevMotion);
	ssd1306_WriteString(line2, Font_7x10,0x1);
	ssd1306_SetCursor(5,50);
	sprintf(line2,"Time us:%u",time_us);
	ssd1306_WriteString(line2, Font_7x10,0x1);
	ssd1306_UpdateScreen();
	HAL_Delay(2000);
}

void AlertOLED(void)
{
  ssd1306_Fill(0x00);
  ssd1306_SetCursor(5,5);
  ssd1306_WriteString(intrusion, Font_7x10, 0x1);
//  ssd1306_SetCursor(5,15);
//  ssd1306_WriteString(detected, Font_11x18, 0x1);
  ssd1306_SetCursor(5,20);
  sprintf(line1,"Distance:%lu %lu",distance,prevDistance);
  ssd1306_WriteString(line1, Font_7x10,0x1);
  ssd1306_SetCursor(5,35);
  sprintf(line2,"Movement:%u %u",motion, prevMotion);
  ssd1306_WriteString(line2, Font_7x10,0x1);
  ssd1306_SetCursor(5,50);
  sprintf(line2,"Time us:%u",time_us);
  ssd1306_WriteString(line2, Font_7x10,0x1);
  ssd1306_UpdateScreen();
  HAL_Delay(500);
}

void OLEDButton(void)
{
	ssd1306_Fill(0x00);
	ssd1306_SetCursor(5,5);
	sprintf(line1,"PB : %u",pushButton);
	ssd1306_WriteString(line1, Font_7x10,0x1);
	ssd1306_UpdateScreen();
	HAL_Delay(1000);
}

void openDoor(void)
{
//	__HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, 1500);   // 0° (0.5ms)
	Servo_SetAngle(0);
	doorState = OPEN;
	HAL_Delay(2000);
}

void closeDoor(void)
{
//	__HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_2, 1000);  // 90° (1.5ms)
	Servo_SetAngle(90);
	doorState = CLOSED;
	HAL_Delay(2000);

}

void BuzzerON(void)
{
    HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN , GPIO_PIN_SET);
}

void BuzzerOFF(void)
{
	HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN , GPIO_PIN_RESET);
}

void LedON(void)
{
	HAL_GPIO_WritePin(LED_PORT, LED_PIN , GPIO_PIN_SET);
}

void LedOFF(void)
{
	HAL_GPIO_WritePin(LED_PORT, LED_PIN , GPIO_PIN_RESET);
}

void OLEDStart(void)
{
	ssd1306_Fill(0x00);
	ssd1306_UpdateScreen();

	ssd1306_SetCursor(5,5);
	ssd1306_WriteString(initText0, Font_7x10,0x1);
	ssd1306_SetCursor(5,15);
	ssd1306_WriteString(initText1, Font_7x10,0x1);
	ssd1306_SetCursor(5,30);
	ssd1306_WriteString(initText2, Font_7x10,0x1);
	ssd1306_SetCursor(5,40);
	ssd1306_WriteString(initText3, Font_7x10,0x1);
    ssd1306_UpdateScreen();

    HAL_Delay(2000);
}

void OLEDDoorStatus(void)
{
	ssd1306_Fill(0x00);
	ssd1306_UpdateScreen();

	ssd1306_SetCursor(5,5);
	ssd1306_WriteString(doorTitle, Font_11x18,0x1);
	if ( doorState == CLOSED )
	{
		ssd1306_SetCursor(5,25);
		ssd1306_WriteString(doorClosed, Font_11x18,0x1);
	}
	else
	{
		ssd1306_SetCursor(5,25);
		ssd1306_WriteString(doorOpened, Font_11x18,0x1);
	}
    ssd1306_UpdateScreen();

    HAL_Delay(2000);
}

void getDistance(void)
{
	HAL_GPIO_WritePin(TRIG_PORT, TRIG_PIN, GPIO_PIN_RESET);
	delay_us(2);                         // ensure clean low
	HAL_GPIO_WritePin(TRIG_PORT, TRIG_PIN, GPIO_PIN_SET);
	delay_us(10);
	HAL_GPIO_WritePin(TRIG_PORT, TRIG_PIN, GPIO_PIN_RESET);

	/* Wait for ECHO to go HIGH (with timeout) */
	startTick = HAL_GetTick();
	timeout_ms = 50; // 50 ms timeout
	while (HAL_GPIO_ReadPin(ECHO_PORT, ECHO_PIN) == GPIO_PIN_RESET)
	{
	  if ((HAL_GetTick() - startTick) > timeout_ms)
	  {
	    /* timeout */
		break;
	  }
	}

	if (HAL_GPIO_ReadPin(ECHO_PORT, ECHO_PIN) == GPIO_PIN_SET)
	{
	  tstart = __HAL_TIM_GET_COUNTER(&htim6);

	  /* wait for ECHO to go LOW or timeout */
	  startTick = HAL_GetTick();
	  while (HAL_GPIO_ReadPin(ECHO_PORT, ECHO_PIN) == GPIO_PIN_SET)
	  {
	    if ((HAL_GetTick() - startTick) > timeout_ms) break;
	  }
	  tend = __HAL_TIM_GET_COUNTER(&htim6);

	  /* time in microseconds (works with unsigned wrap) */
	  time_us = (tend >= tstart) ? (tend - tstart) : (0xFFFF - tstart + tend + 1);

      distance = (uint32_t)(time_us * 0.01715f);
	}
}

void isMovement(void)
{
	motion = (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_SET) ? 0 : 1;
}


/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
