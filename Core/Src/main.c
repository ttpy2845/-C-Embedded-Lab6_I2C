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

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
// набір нот для CS43L22 (має обмеження, доступні лиш C4 та C5-C7, а це сумно)
#define NOTE_C4 0x0
#define NOTE_C5 0x1
#define NOTE_D5 0x2
#define NOTE_E5 0x3
#define NOTE_F5 0x4
#define NOTE_G5 0x5
#define NOTE_A5 0x6
#define NOTE_B5 0x7
#define NOTE_C6 0x8
#define NOTE_D6 0x9
#define NOTE_E6 0xA
#define NOTE_F6 0xB
#define NOTE_G6 0xC
#define NOTE_A6 0xD
#define NOTE_B6 0xE
#define NOTE_C7 0xF
#define NOTE_OFF 0x10 // код для паузи
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c1;

I2S_HandleTypeDef hi2s3;
DMA_HandleTypeDef hdma_spi3_tx;

/* USER CODE BEGIN PV */
#define CS43L22_I2C_ADDR  0x94 // адреса чіпа

int16_t silent_buffer[100] = {0};

// структура для легшої роботи з нотами
typedef struct {
	uint8_t note;
	uint16_t duration;
} Note;



Note rada_voting[] = {

    {NOTE_F6, 200}, {NOTE_OFF, 800},// 10

    {NOTE_E6, 200}, {NOTE_OFF, 800},// 9

    {NOTE_D6, 200}, {NOTE_OFF, 800},// 8

    {NOTE_C6, 200}, {NOTE_OFF, 800},// 7

    {NOTE_B5, 200}, {NOTE_OFF, 800},// 6

    {NOTE_A5, 200}, {NOTE_OFF, 800},// 5

    {NOTE_G5, 200}, {NOTE_OFF, 800},// 4

    {NOTE_F5, 200}, {NOTE_OFF, 800},// 3

    {NOTE_E5, 200}, {NOTE_OFF, 900},// 2

	{NOTE_G6, 190}, // 1

};

#define melody_length   (sizeof(rada_voting) / sizeof(Note))

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_I2C1_Init(void);
static void MX_I2S3_Init(void);
/* USER CODE BEGIN PFP */
void Play_tone(uint8_t note, uint16_t duration);
void CS43L22_Init(I2C_HandleTypeDef *hi2c);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void CS43L22_Init(I2C_HandleTypeDef *hi2c) {

	uint8_t TxData[2];

	HAL_GPIO_WritePin(GPIOD, GPIO_PIN_4, GPIO_PIN_RESET);
	HAL_Delay(10);
	HAL_GPIO_WritePin(GPIOD, GPIO_PIN_4, GPIO_PIN_SET);
	HAL_Delay(10);

	// налаштовуємо абслютно зрозумілі регістри
	TxData[0] = 0x02; TxData[1] = 0x01; HAL_I2C_Master_Transmit(hi2c, CS43L22_I2C_ADDR, TxData, 2, 10); // Power Down
	TxData[0] = 0x04; TxData[1] = 0xAF; HAL_I2C_Master_Transmit(hi2c, CS43L22_I2C_ADDR, TxData, 2, 10); // Headphones ON
	TxData[0] = 0x05; TxData[1] = 0x81; HAL_I2C_Master_Transmit(hi2c, CS43L22_I2C_ADDR, TxData, 2, 10); // Auto Clock
	TxData[0] = 0x06; TxData[1] = 0x04; HAL_I2C_Master_Transmit(hi2c, CS43L22_I2C_ADDR, TxData, 2, 10); // Interface
	TxData[0] = 0x1A; TxData[1] = 0x00; HAL_I2C_Master_Transmit(hi2c, CS43L22_I2C_ADDR, TxData, 2, 10); // Stereo

	// налаштовуємо гучність поменше аби не оглухнути
	TxData[0] = 0x20; TxData[1] = 0x18; HAL_I2C_Master_Transmit(hi2c, CS43L22_I2C_ADDR, TxData, 2, 10);
	TxData[0] = 0x21; TxData[1] = 0x18; HAL_I2C_Master_Transmit(hi2c, CS43L22_I2C_ADDR, TxData, 2, 10);
	TxData[0] = 0x1D; TxData[1] = 0x20; HAL_I2C_Master_Transmit(hi2c, CS43L22_I2C_ADDR, TxData, 2, 10);

	TxData[0] = 0x1E; TxData[1] = 0xC0; HAL_I2C_Master_Transmit(hi2c, CS43L22_I2C_ADDR, TxData, 2, 10);

	// вмикаємо звук
	TxData[0] = 0x02; TxData[1] = 0x9E; HAL_I2C_Master_Transmit(hi2c, CS43L22_I2C_ADDR, TxData, 2, 10);
}


void Play_tone(uint8_t note, uint16_t duration) {

	uint8_t TxData[2];

    if (note == NOTE_OFF) {
        TxData[0] = 0x1E; TxData[1] = 0x00;
        HAL_I2C_Master_Transmit(&hi2c1, CS43L22_I2C_ADDR, TxData, 2, 10);
    } else {
        // вставновлюємо частоту
        TxData[0] = 0x1C; TxData[1] = (note << 4) | 0x0F;
        HAL_I2C_Master_Transmit(&hi2c1, CS43L22_I2C_ADDR, TxData, 2, 10);

        // вмикаємо звук
        TxData[0] = 0x1E; TxData[1] = 0xC0;
        HAL_I2C_Master_Transmit(&hi2c1, CS43L22_I2C_ADDR, TxData, 2, 10);
    }

    HAL_Delay(duration);

    // staccato (це музичний термін такий https://uk.wikipedia.org/wiki/%D0%A1%D1%82%D0%B0%D0%BA%D0%B0%D1%82%D0%BE), щоб ноти не зливалися
    if (note != NOTE_OFF) {
        TxData[0] = 0x1E; TxData[1] = 0x00;
        HAL_I2C_Master_Transmit(&hi2c1, CS43L22_I2C_ADDR, TxData, 2, 10);
        HAL_Delay(20);
    }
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
  MX_I2C1_Init();
  MX_I2S3_Init();
  /* USER CODE BEGIN 2 */

  CS43L22_Init(&hi2c1);
  HAL_I2S_Transmit_DMA(&hi2s3, (uint16_t *)silent_buffer, 100); // запускаємо DMA аби тактувати чіп і він працював

  int counter = 0;

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
	  if(counter < 3){
		  for(int i = 0; i < melody_length; i++) {
			  Play_tone(rada_voting[i].note, rada_voting[i].duration); // чіпу не вистачає нот (дієзів і бемолів + октави урізані) аби нормально відтворити цю легенду, але і так ніби нормально
		  }
		  // Рішення прийнято !
		  HAL_Delay(2000);

		  counter++;
	  }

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
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 4;
  RCC_OscInitStruct.PLL.PLLN = 168;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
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
  * @brief I2S3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2S3_Init(void)
{

  /* USER CODE BEGIN I2S3_Init 0 */

  /* USER CODE END I2S3_Init 0 */

  /* USER CODE BEGIN I2S3_Init 1 */

  /* USER CODE END I2S3_Init 1 */
  hi2s3.Instance = SPI3;
  hi2s3.Init.Mode = I2S_MODE_MASTER_TX;
  hi2s3.Init.Standard = I2S_STANDARD_PHILIPS;
  hi2s3.Init.DataFormat = I2S_DATAFORMAT_16B;
  hi2s3.Init.MCLKOutput = I2S_MCLKOUTPUT_ENABLE;
  hi2s3.Init.AudioFreq = I2S_AUDIOFREQ_48K;
  hi2s3.Init.CPOL = I2S_CPOL_LOW;
  hi2s3.Init.ClockSource = I2S_CLOCK_PLL;
  hi2s3.Init.FullDuplexMode = I2S_FULLDUPLEXMODE_DISABLE;
  if (HAL_I2S_Init(&hi2s3) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2S3_Init 2 */

  /* USER CODE END I2S3_Init 2 */

}

/**
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMA1_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA1_Stream5_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Stream5_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA1_Stream5_IRQn);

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
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOD, GPIO_PIN_4, GPIO_PIN_RESET);

  /*Configure GPIO pin : PD4 */
  GPIO_InitStruct.Pin = GPIO_PIN_4;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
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
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  * where the assert_param error has occurred.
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
