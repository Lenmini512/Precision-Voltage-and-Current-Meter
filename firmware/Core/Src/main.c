/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <string.h>
#include "ssd1306.h"
#include "fonts.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;

I2C_HandleTypeDef hi2c1;

UART_HandleTypeDef huart1;

/* USER CODE BEGIN PV */
float R_VOLT_TOP  = 9890.0f;  // Acts as R2 in your math
float R_VOLT_BOT  = 30011.0f; // Acts as R1 in your math
float R_SHUNT_HI  = 0.3f;
float R_SHUNT_LO  = 30.0f;
float OPAMP_GAIN  = 2.0f;
float V_REF       = 3.054f;

char displayBuff[32];
char uartBuff[64]; // Increased size for timestamp + data
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_ADC1_Init(void);
static void MX_I2C1_Init(void);
static void MX_USART1_UART_Init(void);
/* USER CODE BEGIN PFP */
float Measure_ADC_Voltage(uint32_t channel);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
float Measure_ADC_Voltage(uint32_t channel)
{
    ADC_ChannelConfTypeDef sConfig = {0};

    hadc1.Instance->SQR1 = 0;
    hadc1.Instance->SQR2 = 0;
    hadc1.Instance->SQR3 = 0;

    sConfig.Channel = channel;
    sConfig.Rank = 1;
    sConfig.SamplingTime = ADC_SAMPLETIME_28CYCLES; // Fast sample time

    // Dynamically configures only the requested channel (saves power)
    if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
    {
        Error_Handler();
    }

    uint32_t rawADC_Sum = 0;
    const int numSamples = 4; // Minimal averaging for ~2kS/s speed

    for (int i = 0; i < numSamples; i++)
    {
        HAL_ADC_Start(&hadc1);
        if (HAL_ADC_PollForConversion(&hadc1, 1) == HAL_OK)
        {
            rawADC_Sum += HAL_ADC_GetValue(&hadc1);
        }
        HAL_ADC_Stop(&hadc1);
    }

    uint32_t rawADC = rawADC_Sum / numSamples;

    if (rawADC < 0) rawADC = 0; // Deadband filter for zero-snapping

    // This handles the (rawValue * (3.054f / 4095.0f)) from your snippet natively
    return (float)rawADC * (V_REF / 4095.0f);
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* MCU Configuration--------------------------------------------------------*/
  HAL_Init();
  SystemClock_Config();

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_ADC1_Init();
  MX_I2C1_Init();
  MX_USART1_UART_Init();

  /* USER CODE BEGIN 2 */
  SSD1306_Init();
  SSD1306_Fill(0);
  SSD1306_GotoXY(10, 20);
  SSD1306_Puts("Initializing...", &Font_7x10, 1);
  SSD1306_UpdateScreen();
  HAL_Delay(500);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  uint8_t prev_mode = 0xFF;
  uint32_t last_oled_update = 0;

  while (1)
  {
      // Read the 3 new selector pins on GPIOB
      int b0 = HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_0); // 100 Voltage
      int b1 = HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_1); // 010 Micro
      int b2 = HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_2); // 001 Milli

      uint8_t current_mode = 3; // Default to 3 (Standby/Invalid)

      // Determine mode based on 3-pin logic
      if (b0 == 1 && b1 == 0 && b2 == 0)      current_mode = 0; // VOLTAGE
      else if (b0 == 0 && b1 == 1 && b2 == 0) current_mode = 1; // MICRO CURRENT
      else if (b0 == 0 && b1 == 0 && b2 == 1) current_mode = 2; // MILLI CURRENT

      // --- 1. HANDLE MODE CHANGE ---
      if (current_mode != prev_mode)
      {
          SSD1306_Fill(0);
          SSD1306_GotoXY(0, 0);

          if (current_mode == 0)      // VOLTAGE
          {
              SSD1306_Puts("MODE: VOLTAGE", &Font_7x10, 1);
              sprintf(displayBuff, "0.00 V");
          }
          else if (current_mode == 1) // MICRO CURRENT
          {
              SSD1306_Puts("MODE: MICRO CUR", &Font_7x10, 1);
              sprintf(displayBuff, "0.000 uA");
          }
          else if (current_mode == 2) // MILLI CURRENT
          {
              SSD1306_Puts("MODE: MILLI CUR", &Font_7x10, 1);
              sprintf(displayBuff, "0.000 mA");
          }
          else // STANDBY / ALL ZEROES
          {
              SSD1306_Puts("MODE: STANDBY", &Font_7x10, 1);
              sprintf(displayBuff, "---");
          }

          SSD1306_GotoXY(5, 30);
          SSD1306_Puts(displayBuff, &Font_11x18, 1);
          SSD1306_UpdateScreen();

          prev_mode = current_mode;
      }

      // --- 2. MEASUREMENTS ---
      // Only measure and transmit if a valid mode is selected (not standby)
      if (current_mode != 3)
      {
          float vGnd = Measure_ADC_Voltage(ADC_CHANNEL_3);
          float final_value = 0.0f;
          uint32_t current_time = HAL_GetTick(); // Get timestamp

          if (current_mode == 0) // VOLTAGE (100)
          {
              // Get raw voltage (Vout) from the pin
              float vRaw = Measure_ADC_Voltage(ADC_CHANNEL_0);

              // Get the difference value from ground
              float vOut_diff = (vRaw > vGnd) ? (vRaw - vGnd) : 0.0f;

              // Apply your custom math: Vin = Vout * ((R1 + R2) / R1)
              float R1 = R_VOLT_BOT;
              float R2 = R_VOLT_TOP;
              final_value = vOut_diff * ((R1 + R2) / R1);

              sprintf(displayBuff, "%d.%02d V", (int)final_value, (int)((final_value - (int)final_value) * 100));
              sprintf(uartBuff, "%lu,%d.%02d\r\n", current_time, (int)final_value, (int)((final_value - (int)final_value) * 100));
          }
          else if (current_mode == 1) // MICRO CURRENT (010)
          {
              float vRaw = Measure_ADC_Voltage(ADC_CHANNEL_2);
              float vPin = (vRaw > vGnd) ? (vRaw - vGnd) : 0.0f;
              if (vPin < 0.0015f) vPin = 0.0f;
              final_value = (vPin / OPAMP_GAIN) / R_SHUNT_LO * 1000000.0f;

              sprintf(displayBuff, "%d.%03d uA", (int)final_value, (int)((final_value - (int)final_value) * 1000));
              sprintf(uartBuff, "%lu,%d.%03d\r\n", current_time, (int)final_value, (int)((final_value - (int)final_value) * 1000));
          }
          else if (current_mode == 2) // MILLI CURRENT (001)
          {
              float vRaw = Measure_ADC_Voltage(ADC_CHANNEL_1);
              float vPin = (vRaw > vGnd) ? (vRaw - vGnd) : 0.0f;
              if (vPin < 0.002f) vPin = 0.0f;
              final_value = (vPin / OPAMP_GAIN) / R_SHUNT_HI * 1000.0f;

              sprintf(displayBuff, "%d.%03d mA", (int)final_value, (int)((final_value - (int)final_value) * 1000));
              sprintf(uartBuff, "%lu,%d.%03d\r\n", current_time, (int)final_value, (int)((final_value - (int)final_value) * 1000));
          }

          // --- 3. BLUETOOTH / EXCEL STREAMING ---
          HAL_UART_Transmit(&huart1, (uint8_t*)uartBuff, strlen(uartBuff), HAL_MAX_DELAY);
      }

      // --- 4. NON-BLOCKING OLED UPDATE ---
      if (HAL_GetTick() - last_oled_update >= 200)
      {
          SSD1306_Fill(0);

          SSD1306_GotoXY(0, 0);
          if (current_mode == 0) SSD1306_Puts("MODE: VOLTAGE", &Font_7x10, 1);
          else if (current_mode == 1) SSD1306_Puts("MODE: MICRO CUR", &Font_7x10, 1);
          else if (current_mode == 2) SSD1306_Puts("MODE: MILLI CUR", &Font_7x10, 1);
          else SSD1306_Puts("MODE: STANDBY", &Font_7x10, 1);

          SSD1306_GotoXY(5, 30);
          SSD1306_Puts(displayBuff, &Font_11x18, 1);
          SSD1306_UpdateScreen();

          last_oled_update = HAL_GetTick();
      }
    /* USER CODE END WHILE */
  }
}

/**
  * @brief System Clock Configuration
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief ADC1 Initialization Function
  */
static void MX_ADC1_Init(void)
{
  ADC_ChannelConfTypeDef sConfig = {0};

  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV2;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.ScanConvMode = DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 1;
  hadc1.Init.DMAContinuousRequests = DISABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief I2C1 Initialization Function
  */
static void MX_I2C1_Init(void)
{
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 400000;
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
  * @brief USART1 Initialization Function
  */
static void MX_USART1_UART_Init(void)
{
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 230400;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief GPIO Initialization Function
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /* Configure GPIO pins : PB0, PB1, PB2 (Mode Selectors) */
  GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
}

void Error_Handler(void)
{
  __disable_irq();
  while (1)
  {
  }
}

#ifdef  USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line)
{
}
#endif /* USE_FULL_ASSERT */
