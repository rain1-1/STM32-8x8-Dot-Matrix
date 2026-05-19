/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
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
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "max7219.h"
#include "mpu6050.h"
#include <stdlib.h>  // 用于 srand 和 rand 函数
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
I2C_HandleTypeDef hi2c1;

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
// 全局变量：8个点的位置（每行一个点）
uint8_t ball_x[8] = {0};
uint8_t ball_y[8] = {0};
#define DIN_PIN  GPIO_PIN_3
#define DIN_PORT GPIOB
#define CLK_PIN  GPIO_PIN_4
#define CLK_PORT GPIOB
#define CS_PIN   GPIO_PIN_5
#define CS_PORT  GPIOB

// 自检函数（所有单元顺序闪烁）
void SelfTest(void)
{
    uint8_t i, j;
    
    // 所有单元顺序闪烁：逐个点亮每个LED
    for(i=0; i<8; i++)
    {
        for(j=0; j<8; j++)
        {
            MAX7219_Clear();           // 清除显示
            MAX7219_SetPoint(j, i, 1); // 点亮当前单元
            HAL_Delay(80);             // 每个点亮80ms，8×8×80ms=5.12s，远小于30s
        }
    }
    
    // 全部点亮再熄灭
    for(i=0; i<8; i++)
    {
        for(j=0; j<8; j++)
        {
            MAX7219_SetPoint(j, i, 1);
        }
    }
    HAL_Delay(500);
    MAX7219_Clear();
}

uint32_t random_seed __attribute__((section(".noinit"))); 
uint32_t my_rand(void)
{
    random_seed = random_seed * 1103515245 + 12345;
    return (random_seed / 65536) % 32768;
}
// 随机初始化：每行一个点，位置随机
void RandomInit(void)
{
    uint8_t i;
    
    // 第一次上电种子为0，赋值默认值；复位时种子保留上次值，绝对变化！
    if(random_seed == 0)
    {
        random_seed = 0xABCD1234;
    }

    // 用种子生成随机点
    for(i=0; i<8; i++)
    {
        ball_y[i] = i;
        ball_x[i] = my_rand() % 8;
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
  // 使用头文件中的声明
  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_I2C1_Init();
  /* USER CODE BEGIN 2 */
  MAX7219_Init();
  MPU6050_Init();
  HAL_Delay(100);  // 等待传感器稳定
  
  // 1. 自检（题目2）
  SelfTest();
  
  // 2. 随机点亮初始化（题目3）
  RandomInit();
  
  // 刷新显示
  MAX7219_Clear();
  for(uint8_t i=0; i<8; i++) {
      MAX7219_SetPoint(ball_x[i], ball_y[i], 1);
  }
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    int16_t ax, ay, az;
    uint8_t i;
    
    // 3. 读加速度（题目4、5：滚珠效果）
    MPU6050_Read_Acc(&ax, &ay, &az);

    // ========== 核心参数（可调） ==========
    int dead_zone = 2000;     // 微动死区（增大范围，让珠子在一定角度内停留）
    int max_threshold = 3000; // 触发整行/列/四角的力度（也适当增大）

    // ========== 平滑移动变量 ==========
    int speed_x = 0, speed_y = 0;
    uint8_t target_x, target_y;

    // 计算基础移动方向
    if(ay > dead_zone) speed_x = 1;
    else if(ay < -dead_zone) speed_x = -1;

    if(ax > dead_zone) speed_y = -1;
    else if(ax < -dead_zone) speed_y = 1;

    // ==================== 模式1：斜向大倾斜 → 四角聚拢（平滑） ====================
    if( (abs(ax) > max_threshold) && (abs(ay) > max_threshold) )
    {
        target_x = (ay > 0) ? 7 : 0;
        target_y = (ax < 0) ? 7 : 0;
        
        // 所有球平滑移动到角落（无跳变）
        for(i=0; i<8; i++)
        {
            if(ball_x[i] < target_x) ball_x[i]++;
            if(ball_x[i] > target_x) ball_x[i]--;
            if(ball_y[i] < target_y) ball_y[i]++;
            if(ball_y[i] > target_y) ball_y[i]--;
        }
    }
    // ==================== 模式2：左右大倾斜 → 平滑渐变整列（竖条） ====================
    else if(abs(ay) > max_threshold)
    {
        target_x = (ay > 0) ? 7 : 0;
        // ✅ 优化：平滑填充整列，不瞬间跳变！从点慢慢铺开成竖条
        for(i=0; i<8; i++)
        {
            // X轴平滑移动到目标列
            if(ball_x[i] < target_x) ball_x[i]++;
            if(ball_x[i] > target_x) ball_x[i]--;
            // Y轴平滑填充整行（慢慢铺满整列）
            if(ball_y[i] < i) ball_y[i]++;
            if(ball_y[i] > i) ball_y[i]--;
        }
    }
    // ==================== 模式3：上下大倾斜 → 平滑渐变整行（横条） ====================
    else if(abs(ax) > max_threshold)
    {
        target_y = (ax < 0) ? 7 : 0;
        // ✅ 优化：平滑填充整行，不瞬间跳变！从点慢慢铺开成横条
        for(i=0; i<8; i++)
        {
            // Y轴平滑移动到目标行
            if(ball_y[i] < target_y) ball_y[i]++;
            if(ball_y[i] > target_y) ball_y[i]--;
            // X轴平滑填充整列（慢慢铺满整行）
            if(ball_x[i] < i) ball_x[i]++;
            if(ball_x[i] > i) ball_x[i]--;
        }
    }
    // ==================== 模式4：轻微倾斜 → 平滑移动 ====================
    else
    {
        for(i=0; i<8; i++)
        {
            // 左右移动
            if(speed_x > 0 && ball_x[i] < 7) ball_x[i]++;
            if(speed_x < 0 && ball_x[i] > 0) ball_x[i]--;
            // 上下移动
            if(speed_y > 0 && ball_y[i] < 7) ball_y[i]++;
            if(speed_y < 0 && ball_y[i] > 0) ball_y[i]--;
        }
    }
    
    // 刷新点阵
    MAX7219_Clear();
    for(i=0; i<8; i++)
    {
        MAX7219_SetPoint(ball_x[i], ball_y[i], 1);
    }
    
    HAL_Delay(30);
  }
  /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  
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
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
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
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_3|GPIO_PIN_4|GPIO_PIN_5, GPIO_PIN_RESET);

  /*Configure GPIO pins : PB3 PB4 PB5 */
  GPIO_InitStruct.Pin = GPIO_PIN_3|GPIO_PIN_4|GPIO_PIN_5;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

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