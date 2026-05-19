#ifndef __MPU6050_H
#define __MPU6050_H

#include "stm32f1xx_hal.h"

#define MPU6050_ADDR 0xD0
#define MPU6050_PWR_MGMT_1 0x6B
#define MPU6050_ACCEL_XOUT_H 0x3B

void MPU6050_Init(void);
void MPU6050_Read_Acc(int16_t *ax, int16_t *ay, int16_t *az);

#endif