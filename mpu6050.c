#include "mpu6050.h"

extern I2C_HandleTypeDef hi2c1;

void MPU6050_Init(void)
{
    uint8_t reg = 0x00;
    // 唤醒MPU6050
    HAL_I2C_Mem_Write(&hi2c1, MPU6050_ADDR, MPU6050_PWR_MGMT_1, 1, &reg, 1, HAL_MAX_DELAY);
}

void MPU6050_Read_Acc(int16_t *ax, int16_t *ay, int16_t *az)
{
    uint8_t buf[6];
    HAL_I2C_Mem_Read(&hi2c1, MPU6050_ADDR, MPU6050_ACCEL_XOUT_H, 1, buf, 6, HAL_MAX_DELAY);
    
    *ax = (buf[0] << 8) | buf[1];
    *ay = (buf[2] << 8) | buf[3];
    *az = (buf[4] << 8) | buf[5];
}