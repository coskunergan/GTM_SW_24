/*
 *  Master I2C INT Library
 *
 *  Created on: Apr 28, 2023
 *
 *  Author: Coskun ERGAN
 */

#ifndef I2C_INT_MASTER_H
#define I2C_INT_MASTER_H

#include "FreeRTOS.h"

#define NUMBER_OF_R_ZONE     0
#define NUMBER_OF_L_ZONE     4
#define R_ZONE_OFFSET        8
#define FRAME_TRY_COUNT      8
#define LOST_FRAME_TRY_COUNT 8

#define I2C_BIT_DELAY_US   100
#define ACK_DELAY_BIT       50 // ~6mSn
#define CLK_STRETCHING_DELAY_BIT  17 // ~2.05mSn

#define SET_SDA()   SET_PE1_IO_IN
#define CLR_SDA()   DATAE &= ~0x02;SET_PE1_IO_OUT
#define OUT_SDA()
#define IN_SDA()    SET_PE1_IO_IN
#define SDA()       (DATAE & 0x02)

#define SET_SCL()   DATAE |= 0x04
#define CLR_SCL()   DATAE &= ~0x04
#define OUT_SCL()   SET_PE2_IO_OUT

#define NACK    1
#define ACK     0

void xI2CMasterInitMinimal(void);
void vI2CMasterWriteData(uint8_t deviceAddr, uint8_t *dataSource, uint8_t lengthOfData);
void vI2CMasterReadData(uint8_t deviceAddr, uint8_t *target, uint8_t lengthOfData);
void vI2CMasterClose(void);

#endif /* ifndef I2C_INT_MASTER_H */
