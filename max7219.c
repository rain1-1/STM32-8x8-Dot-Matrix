#include "max7219.h"

static void MAX7219_Send_Byte(uint8_t dat)
{
    uint8_t i;
    for(i=0; i<8; i++)
    {
        HAL_GPIO_WritePin(MAX_CLK_GPIO_PORT, MAX_CLK_GPIO_PIN, GPIO_PIN_RESET);
        
        if(dat & 0x80)
            HAL_GPIO_WritePin(MAX_DIN_GPIO_PORT, MAX_DIN_GPIO_PIN, GPIO_PIN_SET);
        else
            HAL_GPIO_WritePin(MAX_DIN_GPIO_PORT, MAX_DIN_GPIO_PIN, GPIO_PIN_RESET);
        
        dat <<= 1;
        HAL_GPIO_WritePin(MAX_CLK_GPIO_PORT, MAX_CLK_GPIO_PIN, GPIO_PIN_SET);
    }
}

void MAX7219_Write(uint8_t addr, uint8_t data)
{
    HAL_GPIO_WritePin(MAX_CS_GPIO_PORT, MAX_CS_GPIO_PIN, GPIO_PIN_RESET);
    MAX7219_Send_Byte(addr);
    MAX7219_Send_Byte(data);
    HAL_GPIO_WritePin(MAX_CS_GPIO_PORT, MAX_CS_GPIO_PIN, GPIO_PIN_SET);
}

void MAX7219_Init(void)
{
    // 确保CS引脚初始为高电平（未选中状态）
    HAL_GPIO_WritePin(MAX_CS_GPIO_PORT, MAX_CS_GPIO_PIN, GPIO_PIN_SET);
    
    MAX7219_Write(0x09, 0x00);   // 不使用BCD译码
    MAX7219_Write(0x0A, 0x04);   // 亮度0~F，0x04适中
    MAX7219_Write(0x0B, 0x07);   // 扫描8行（0~7）
    MAX7219_Write(0x0C, 0x01);   // 正常工作模式
    MAX7219_Write(0x0F, 0x00);   // 关闭测试模式
    MAX7219_Clear();
}

// 全局缓冲区，用于存储点阵数据
static uint8_t max7219_buffer[8] = {0};

void MAX7219_Clear(void)
{
    uint8_t i;
    for(i=0; i<8; i++) {
        max7219_buffer[i] = 0;
        MAX7219_Write(i+1, 0x00);
    }
}

// x:0~7 列，y:0~7 行
void MAX7219_SetPoint(uint8_t x, uint8_t y, uint8_t en)
{
    if(en)
        max7219_buffer[y] |= (1 << x);
    else
        max7219_buffer[y] &= ~(1 << x);
    
    MAX7219_Write(y+1, max7219_buffer[y]);
}