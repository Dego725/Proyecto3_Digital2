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
#include <stdio.h>
#include <stdint.h>
#include <math.h>
#include "Neopixel.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

#define OFF_VALUE 3950 // Cuando un carrito se coloca arriba de la fotoresistencia, el valor del adc es mayor a:

#define Slave1 0x20
#define Slave1_WRITE (Slave1 <<1) & 0b11111110
#define Slave1_READ (Slave1 << 1) | 0x01
#define Slave2 0x55
#define Slave2_WRITE (Slave2 <<1) & 0b11111110
#define Slave2_READ (Slave2 << 1) | 0x01


/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;
DMA_HandleTypeDef hdma_adc1;

I2C_HandleTypeDef hi2c1;

TIM_HandleTypeDef htim3;
TIM_HandleTypeDef htim6;
DMA_HandleTypeDef hdma_tim3_ch1_trig;

UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */

uint16_t parqueos[4]; // Lista que contiene la informacion de cada parqueo P1, P2, P3, P4

uint16_t p1 = 0;
uint16_t p2 = 0;
uint16_t p3 = 0;
uint16_t p4 = 0;

//Contador de parqueo en nucleo_display = nucleo 1

uint8_t parqueo_counter_1 = 0b00000000;
uint8_t parqueo_counter_2 = 0b11110000; //Contador que debe alterarse desde el bus I2C
uint8_t parqueo_counter_out = 0;
uint8_t fdisplay = 0;
uint8_t bits = 0;

float brilloled;

uint8_t parqueo2_buffer_RX[1]; // Recepcion de parqueos
uint8_t parqueo1_buffer_TX[1];  //Envio
uint8_t pout_buffer_TX[1];


/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_ADC1_Init(void);
static void MX_I2C1_Init(void);
static void MX_TIM6_Init(void);
static void MX_TIM3_Init(void);
/* USER CODE BEGIN PFP */

void actualizar_parqueo_counter_1(void); // Actualizar parqueo_counter_1
void Display_out(uint8_t parqueo_counter);	//Actualizar display del parqueo
uint8_t swap_nibbles(uint8_t x);

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

//ADC complete conversion Callback
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{

}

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
  MX_DMA_Init();
  MX_USART2_UART_Init();
  MX_ADC1_Init();
  MX_I2C1_Init();
  MX_TIM6_Init();
  MX_TIM3_Init();
  /* USER CODE BEGIN 2 */

  //Inializar ADC con DMA
  HAL_ADC_Start_DMA(&hadc1, (uint32_t*)parqueos, 4);

  //Inializat timer con interrupcion

  HAL_TIM_Base_Start_IT(&htim6);

  	pixelClear();
  	setPixelColor(0, 0, 255, 0); // Rojo
  	setPixelColor(1, 0, 255, 0); // Verde
  	setPixelColor(2, 0, 255, 0);
  	setPixelColor(3, 0, 255, 0);
  	setBrightness(100);
  	pixelShow();

//  //Inicializar comunicacion I2C con interrupcion
//
//  if(HAL_I2C_EnableListen_IT(&hi2c1) != HAL_OK){
//	  Error_Handler();
//  }

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {


	  //Enviar al esclavo NUCLEO_PANTALLA
	  parqueo1_buffer_TX[0]=parqueo_counter_1;
	  HAL_I2C_Master_Transmit(&hi2c1, Slave1_WRITE, parqueo1_buffer_TX, 1, HAL_MAX_DELAY);
	  HAL_Delay(500);

	  //RECIBIR DE NUCLEO_pANTALLA

	  HAL_I2C_Master_Receive(&hi2c1, Slave1_READ, (uint8_t*)parqueo2_buffer_RX, 1, HAL_MAX_DELAY);
	  parqueo_counter_2 = parqueo2_buffer_RX[0]; //Actualizar parqueos 2

	  parqueo_counter_out = ((parqueo_counter_2 & 0x0F) << 4)|(parqueo_counter_1 & 0x0F); //Actualizar cuenta total de parqueos


	  pout_buffer_TX[0]=swap_nibbles(parqueo_counter_out);;
	  HAL_I2C_Master_Transmit(&hi2c1, Slave2_WRITE, pout_buffer_TX, 1, HAL_MAX_DELAY);
	  HAL_Delay(500);

	  actualizar_parqueo_counter_1(); // Actualizar el contador de parqueo 1

	  if(fdisplay == 1){
	  	  			bits = __builtin_popcount(parqueo_counter_out);
	  	  			bits = 8-bits;
	  	  			fdisplay = 0;
	  	  		}

	  	  //Actualizar contador general
	  	 // parqueo_counter_out = parqueo_counter_1 | parqueo_counter_2;


	  	  //Imprimir en el display el numero de parqueos
	  	  Display_out(bits);

    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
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
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 16;
  RCC_OscInitStruct.PLL.PLLN = 336;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV4;
  RCC_OscInitStruct.PLL.PLLQ = 2;
  RCC_OscInitStruct.PLL.PLLR = 2;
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
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC1_Init(void)
{

  /* USER CODE BEGIN ADC1_Init 0 */

  /* USER CODE END ADC1_Init 0 */

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /** Configure the global features of the ADC (Clock, Resolution, Data Alignment and number of conversion)
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.ScanConvMode = ENABLE;
  hadc1.Init.ContinuousConvMode = ENABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 4;
  hadc1.Init.DMAContinuousRequests = ENABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_0;
  sConfig.Rank = 1;
  sConfig.SamplingTime = ADC_SAMPLETIME_480CYCLES;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_1;
  sConfig.Rank = 2;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_4;
  sConfig.Rank = 3;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_8;
  sConfig.Rank = 4;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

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
  * @brief TIM3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM3_Init(void)
{

  /* USER CODE BEGIN TIM3_Init 0 */

  /* USER CODE END TIM3_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};

  /* USER CODE BEGIN TIM3_Init 1 */

  /* USER CODE END TIM3_Init 1 */
  htim3.Instance = TIM3;
  htim3.Init.Prescaler = 0;
  htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim3.Init.Period = 105-1;
  htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim3) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim3, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Init(&htim3) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim3, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM3_Init 2 */

  /* USER CODE END TIM3_Init 2 */
  HAL_TIM_MspPostInit(&htim3);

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
  htim6.Init.Prescaler = 8399;
  htim6.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim6.Init.Period = 9999;
  htim6.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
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

  /* USER CODE END TIM6_Init 2 */

}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMA2_CLK_ENABLE();
  __HAL_RCC_DMA1_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA1_Stream4_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Stream4_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA1_Stream4_IRQn);
  /* DMA2_Stream0_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA2_Stream0_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA2_Stream0_IRQn);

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
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(D_B_GPIO_Port, D_B_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, LD2_Pin|D_G_Pin|D_F_Pin|D_E_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, D_D_Pin|D_C_Pin|D_DP_Pin|D_A_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(D_AA_GPIO_Port, D_AA_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : B1_Pin */
  GPIO_InitStruct.Pin = B1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : D_B_Pin */
  GPIO_InitStruct.Pin = D_B_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(D_B_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : LD2_Pin D_G_Pin D_F_Pin D_E_Pin */
  GPIO_InitStruct.Pin = LD2_Pin|D_G_Pin|D_F_Pin|D_E_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : D_D_Pin D_C_Pin D_DP_Pin D_A_Pin */
  GPIO_InitStruct.Pin = D_D_Pin|D_C_Pin|D_DP_Pin|D_A_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pin : D_AA_Pin */
  GPIO_InitStruct.Pin = D_AA_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(D_AA_GPIO_Port, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */


//Funcion de actualizacion de parqueo_counter_1

void actualizar_parqueo_counter_1(void){

    if (p1 > OFF_VALUE){
    	setPixelColor(3, 255, 0, 0);
    	pixelShow();
    	parqueo_counter_1 |= 0b00000001; //Encender bit de P1

    }else{
    	setPixelColor(3, 0, 255, 0);
    	pixelShow();
    	parqueo_counter_1 &= 0b11111110; //Apagar bit de P1
    }

    if (p2 > OFF_VALUE){
    	setPixelColor(2, 255, 0, 0);
    	pixelShow();
    	parqueo_counter_1 |= 0b00000010; //Encender bit de P1

    }else{
    	setPixelColor(2, 0, 255, 0);
    	pixelShow();
    	parqueo_counter_1 &= 0b11111101; //Apagar bit de P1
    }

    if (p3 > OFF_VALUE){
    	setPixelColor(1, 255, 0, 0);
    	parqueo_counter_1 |= 0b00000100; //Encender bit de P1

    }else{
    	setPixelColor(1, 0, 255, 0);
    	pixelShow();
    	parqueo_counter_1 &= 0b11111011; //Apagar bit de P1
    }

    if (p4 > OFF_VALUE){
    	setPixelColor(0, 255, 0, 0);
    	pixelShow();
    	parqueo_counter_1 |= 0b00001000; //Encender bit de P1

    }else{
    	setPixelColor(0, 0, 255, 0);
		pixelShow();
    	parqueo_counter_1 &= 0b11110111; //Apagar bit de P1
    }

    fdisplay = 1;
}

//Funcion para actualizar parqueo general

void Display_out(uint8_t bits){

	if (bits == 0){

		//Imprimir 0
		HAL_GPIO_WritePin(D_A_GPIO_Port, D_A_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(D_B_GPIO_Port, D_B_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(D_C_GPIO_Port, D_C_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(D_D_GPIO_Port, D_D_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(D_E_GPIO_Port, D_E_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(D_F_GPIO_Port, D_F_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(D_G_GPIO_Port, D_G_Pin, GPIO_PIN_RESET);


	}

	if (bits == 1){

		//Imprimir 1
		HAL_GPIO_WritePin(D_A_GPIO_Port, D_A_Pin, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(D_B_GPIO_Port, D_B_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(D_C_GPIO_Port, D_C_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(D_D_GPIO_Port, D_D_Pin, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(D_E_GPIO_Port, D_E_Pin, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(D_F_GPIO_Port, D_F_Pin, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(D_G_GPIO_Port, D_G_Pin, GPIO_PIN_RESET);

	}

	if (bits == 2){

		//Imprimir 2
		HAL_GPIO_WritePin(D_A_GPIO_Port, D_A_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(D_B_GPIO_Port, D_B_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(D_C_GPIO_Port, D_C_Pin, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(D_D_GPIO_Port, D_D_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(D_E_GPIO_Port, D_E_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(D_F_GPIO_Port, D_F_Pin, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(D_G_GPIO_Port, D_G_Pin, GPIO_PIN_SET);

	}

	if (bits == 3){

		//Imprimir 3
		HAL_GPIO_WritePin(D_A_GPIO_Port, D_A_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(D_B_GPIO_Port, D_B_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(D_C_GPIO_Port, D_C_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(D_D_GPIO_Port, D_D_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(D_E_GPIO_Port, D_E_Pin, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(D_F_GPIO_Port, D_F_Pin, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(D_G_GPIO_Port, D_G_Pin, GPIO_PIN_SET);


	}

	if (bits == 4){

		//Imprimir 4
		HAL_GPIO_WritePin(D_A_GPIO_Port, D_A_Pin, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(D_B_GPIO_Port, D_B_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(D_C_GPIO_Port, D_C_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(D_D_GPIO_Port, D_D_Pin, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(D_E_GPIO_Port, D_E_Pin, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(D_F_GPIO_Port, D_F_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(D_G_GPIO_Port, D_G_Pin, GPIO_PIN_SET);


	}

	if (bits == 5){

		//Imprimir 5
		HAL_GPIO_WritePin(D_A_GPIO_Port, D_A_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(D_B_GPIO_Port, D_B_Pin, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(D_C_GPIO_Port, D_C_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(D_D_GPIO_Port, D_D_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(D_E_GPIO_Port, D_E_Pin, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(D_F_GPIO_Port, D_F_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(D_G_GPIO_Port, D_G_Pin, GPIO_PIN_SET);

	}

	if (bits == 6){

		//Imprimir 6
		HAL_GPIO_WritePin(D_A_GPIO_Port, D_A_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(D_B_GPIO_Port, D_B_Pin, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(D_C_GPIO_Port, D_C_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(D_D_GPIO_Port, D_D_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(D_E_GPIO_Port, D_E_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(D_F_GPIO_Port, D_F_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(D_G_GPIO_Port, D_G_Pin, GPIO_PIN_SET);


	}

	if (bits == 7){

		//Imprimir 7
		HAL_GPIO_WritePin(D_A_GPIO_Port, D_A_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(D_B_GPIO_Port, D_B_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(D_C_GPIO_Port, D_C_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(D_D_GPIO_Port, D_D_Pin, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(D_E_GPIO_Port, D_E_Pin, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(D_F_GPIO_Port, D_F_Pin, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(D_G_GPIO_Port, D_G_Pin, GPIO_PIN_RESET);


	}

	if (bits == 8){

		//Imprimir 8
		HAL_GPIO_WritePin(D_A_GPIO_Port, D_A_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(D_B_GPIO_Port, D_B_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(D_C_GPIO_Port, D_C_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(D_D_GPIO_Port, D_D_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(D_E_GPIO_Port, D_E_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(D_F_GPIO_Port, D_F_Pin, GPIO_PIN_SET);
		HAL_GPIO_WritePin(D_G_GPIO_Port, D_G_Pin, GPIO_PIN_SET);


	}


}

//Interrupcion cada 1 segundos

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM6)
    {
        p1 = (uint16_t)parqueos[0];
        p2 = (uint16_t)parqueos[1];
        p3 = (uint16_t)parqueos[2];
        p4 = (uint16_t)parqueos[3];

        fdisplay = 1;

    }
}

uint8_t swap_nibbles(uint8_t x) {
    return (x << 4) | (x >> 4);
}


//Interrupcion por recepcion I2C


////Callback de envio
//void HAL_I2C_SlaveTxCpltCallback(I2C_HandleTypeDef *hi2c)
//{
//  parqueo1_buffer_TX[0]=parqueo_counter_1; //Enviar parqueo1
//  HAL_I2C_EnableListen_IT(&hi2c);
//}
//
////Callback de recepcion
//void HAL_I2C_SlaveRxCpltCallback(I2C_HandleTypeDef *hi2c)
//{
//  parqueo_counter_2 = parqueos_buffer_RX[0];
//  HAL_I2C_EnableListen_IT(&hi2c);
//}
//
//void HAL_I2C_AddrCallback(I2C_HandleTypeDef *hi2c, uint8_t TransferDirection, uint16_t AddrMatchCode)
//{
//    if (TransferDirection == I2C_DIRECTION_TRANSMIT)
//    {
//        // El maestro escribirá datos → recibimos 1 byte
//        if (HAL_I2C_Slave_Seq_Receive_IT(hi2c, (uint8_t*)parqueos_buffer_RX, 1, I2C_FIRST_AND_LAST_FRAME) != HAL_OK)
//        {
//            Error_Handler();
//        }
//    }
//    else if (TransferDirection == I2C_DIRECTION_RECEIVE)
//    {
//        // El maestro leerá datos → preparamos el byte a enviar
//        parqueo1_buffer_TX[0] = parqueo_counter_1;
//
//        if (HAL_I2C_Slave_Seq_Transmit_IT(hi2c, (uint8_t*)parqueo1_buffer_TX, 1, I2C_FIRST_AND_LAST_FRAME) != HAL_OK)
//        {
//            Error_Handler();
//        }
//    }
//}
//
//
//
//void HAL_I2C_ErrorCallback(I2C_HandleTypeDef *hi2c)
//{
//
//	if(HAL_I2C_GetError(hi2c) != HAL_I2C_ERROR_AF){
//		Error_Handler();
//	}
//
//}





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
