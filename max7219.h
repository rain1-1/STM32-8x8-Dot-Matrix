#ifndef __MAX7219_H
#define __MAX7219_H

#include "stm32f1xx_hal.h"

// 引脚定义（和你硬件完全对应）
#define MAX_DIN_GPIO_PORT    GPIOB
#define MAX_DIN_GPIO_PIN     GPIO_PIN_3

#define MAX_CLK_GPIO_PORT    GPIOB
#define MAX_CLK_GPIO_PIN     GPIO_PIN_4

#define MAX_CS_GPIO_PORT     GPIOB
#define MAX_CS_GPIO_PIN      GPIO_PIN_5

void MAX7219_Write(uint8_t addr, uint8_t data);
void MAX7219_Init(void);
void MAX7219_Clear(void);
void MAX7219_SetPoint(uint8_t x, uint8_t y, uint8_t en);

#endif