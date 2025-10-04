/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2024 STMicroelectronics.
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
#include "bmp280.h"
#include "dht22.h"
#include "ssd1306.h"
#include "ssd1306_fonts.h"
#include <stdio.h>
#include <string.h>

/* Private typedef -----------------------------------------------------------*/
typedef enum {
    DISPLAY_MODE_GRAPHICAL,
    DISPLAY_MODE_TEXTUAL
} DisplayMode_t;

/* Private define ------------------------------------------------------------*/
#define LM75A_ADDRESS (0x48 << 1)
#define V_REF 3.3f
#define TEMP_MIN -10
#define TEMP_MAX 50
#define B1_Pin GPIO_PIN_13
#define B1_GPIO_Port GPIOC

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;
I2C_HandleTypeDef hi2c1;
UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */
DisplayMode_t displayMode = DISPLAY_MODE_GRAPHICAL;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
static void MX_USART2_Init(void);
static void MX_ADC1_Init(void);
/* USER CODE BEGIN PFP */
void DWT_Init(void);
long map(long x, long in_min, long in_max, long out_min, long out_max);
void draw_thermometer(uint8_t x_pos, const char* label, float temp);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void DWT_Init(void) {
    if (!(CoreDebug->DEMCR & CoreDebug_DEMCR_TRCENA_Msk)) {
        CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
        DWT->CYCCNT = 0;
        DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    }
}

long map(long x, long in_min, long in_max, long out_min, long out_max) {
    if (in_max == in_min) return out_min;
    return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}

void draw_thermometer(uint8_t x_pos, const char* label, float temp) {
    char temp_str[10];
    uint8_t therm_y_start = 12, therm_height = 50, therm_width = 12;
    uint8_t therm_y_end = therm_y_start + therm_height;
    
    // ????????? ???????
    ssd1306_SetCursor(x_pos, 0);
    ssd1306_WriteString((char*)label, Font_7x10, White);

    // ?????? ?????????? ? ???????????? ??????????
    ssd1306_DrawRectangle(x_pos, therm_y_start, x_pos + therm_width, therm_y_end, White);
    ssd1306_DrawHLine(x_pos-1, therm_y_end, therm_width+2, White);
    
    // ????? ? ????????? (??????? ??? ??????? ????????)
    for (int t = TEMP_MIN; t <= TEMP_MAX; t += 5) {
        uint8_t y_tick = map(t, TEMP_MIN, TEMP_MAX, therm_y_end, therm_y_start);
        ssd1306_DrawHLine(x_pos + therm_width + 2, y_tick, (t % 10 == 0) ? 5 : 3, White);
    }

    // ??????? ???????????
    if (temp > -999.0f) {
        float temp_clamped = (temp < TEMP_MIN) ? TEMP_MIN : (temp > TEMP_MAX) ? TEMP_MAX : temp;
        uint8_t bar_height = map(temp_clamped, TEMP_MIN, TEMP_MAX, 0, therm_height);
        if (bar_height > 0) {
            ssd1306_FillRectangle(x_pos + 1, therm_y_end - bar_height, x_pos + therm_width - 1, therm_y_end - 1, White);
        }
    }

    // ????? ???????? (?????? "25C" ??? "ERR")
    sprintf(temp_str, (temp <= -999.0f) ? "ERR" : "%.0fC", temp);
    ssd1306_SetCursor(x_pos - 4, therm_y_end + 6);
    ssd1306_WriteString(temp_str, Font_7x10, White);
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
  MX_I2C1_Init();
  MX_USART2_Init();
  MX_ADC1_Init();
  /* USER CODE BEGIN 2 */
  DWT_Init();
  dht22_init(); /* ensure DWT for DHT timing */
  ssd1306_Init();

  /* try init BMP280 (will autodetect 0x76/0x77) */
  (void)bmp280_init(&hi2c1);

	
	if (HAL_ADCEx_Calibration_Start(&hadc1) != HAL_OK) {
    // ????????? ?????? (????? ???????? ??????? ???????????)
    HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, GPIO_PIN_SET);
    HAL_Delay(1000);
    HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, GPIO_PIN_RESET);
}

  uint8_t i2c_rx_data[2];
  float temp_lm75a = 0.0f;
  float temp_bmp = -999.0f;
  float pressure_bmp = -999.0f;
  float temp_dht = -999.0f;
  float hum_dht = -999.0f;
  
  char oled_buffer[30];
  char uart_buffer[150];
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    // ????????? ?????? ???????????? ??????
    if (HAL_GPIO_ReadPin(B1_GPIO_Port, B1_Pin) == GPIO_PIN_RESET) {
        HAL_Delay(50);
        displayMode = (displayMode == DISPLAY_MODE_GRAPHICAL) ? DISPLAY_MODE_TEXTUAL : DISPLAY_MODE_GRAPHICAL;
        while(HAL_GPIO_ReadPin(B1_GPIO_Port, B1_Pin) == GPIO_PIN_RESET);
        HAL_Delay(50);
    }


    // ?????? ????????
    // 1. Read BMP280 and DHT22
    if (bmp280_read(&temp_bmp, &pressure_bmp) != 0) temp_bmp = -999.0f;
    if (dht22_read(DHT22_GPIO_Port, DHT22_Pin, &temp_dht, &hum_dht) != 0){ temp_dht = -999.0f; hum_dht = -999.0f; }
    

    // 3. LM75A (????? I2C)
    if (HAL_I2C_Master_Receive(&hi2c1, LM75A_ADDRESS, i2c_rx_data, 2, 100) == HAL_OK) {
        temp_lm75a = (float)((int16_t)(i2c_rx_data[0] << 8 | i2c_rx_data[1]) >> 7) * 0.5f;
    } else {
        temp_lm75a = -999.0f;
    }

    // ???????????
    ssd1306_Fill(Black);
    
    if (displayMode == DISPLAY_MODE_GRAPHICAL) {
        // ??????????? ?????: ?????????? ? ????? ???????
        draw_thermometer(5, "BMP280", temp_bmp);       // ?????
        draw_thermometer(45, "DHT22", temp_dht);  // ?????
        draw_thermometer(85, "LM75A", temp_lm75a);      // ??????
    } else {
        // ????????? ????? ? ??????????
        sprintf(oled_buffer, "1.BMP280: %.1f C", temp_bmp);
        ssd1306_SetCursor(0, 5);
        ssd1306_WriteString(oled_buffer, Font_7x10, White);
        
        sprintf(oled_buffer, "2.DHT22: %.1f C", temp_dht);
        ssd1306_SetCursor(0, 20);
        ssd1306_WriteString(oled_buffer, Font_7x10, White);
        
        sprintf(oled_buffer, "3.LM75A: %.1f C", temp_lm75a);
        ssd1306_SetCursor(0, 35);
        ssd1306_WriteString(oled_buffer, Font_7x10, White);
    }

    ssd1306_UpdateScreen();
    
    // ????? ? UART (????? ???????)
    sprintf(uart_buffer, "MODE:%s TMP:%.2f DHT_T:%.2f DHT_H:%.2f LM75A:%.2f", 
            (displayMode==DISPLAY_MODE_GRAPHICAL)?"GRAPH":"TEXT", temp_bmp, temp_dht, hum_dht, temp_lm75a);
    HAL_UART_Transmit(&huart2, (uint8_t*)uart_buffer, strlen(uart_buffer), 100);

    // ????????? ??????
    HAL_GPIO_TogglePin(LD2_GPIO_Port, LD2_Pin);
    HAL_Delay(250);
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

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI_DIV2;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL16;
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
  ADC_ChannelConfTypeDef sConfig = {0};

  /** Common config
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 1;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_0;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_1CYCLE_5;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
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
}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_Init(void)
{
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
}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
	HAL_Delay(2000);
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, LD2_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : B1_Pin */
  GPIO_InitStruct.Pin = B1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : LD2_Pin DS18B20_PIN_Pin */
  GPIO_InitStruct.Pin = LD2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}

/* USER CODE BEGIN 4 */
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

#ifdef  USE_FULL_ASSERT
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