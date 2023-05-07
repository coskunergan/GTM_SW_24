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

typedef enum
{
    I2C_IDLE = 0,
    I2C_START,
    I2C_SENDER,
    I2C_RECEIVER,
    I2C_GACK,
    I2C_ACK,
    I2C_NACK,
    I2C_STOP
} I2CState_t;

typedef enum
{
    I2C_SETUP_CLIENT_RESET = 0,
    I2C_SETUP_CLIENT_WAIT,
    I2C_SETUP_SEND_ADDR,
    I2C_SETUP_READ_DATA,
    I2C_SETUP_READY,
    I2C_SETUP_FAIL
} I2CSetup_t;

void xI2CMasterInitMinimal(void);
void vI2CMasterWriteData(uint8_t deviceAddr, uint8_t *dataSource, uint8_t lengthOfData);
void vI2CMasterReadData(uint8_t deviceAddr, uint8_t *target, uint8_t lengthOfData);
I2CState_t vI2CMasterGetState(void);
void vI2CMasterClose(void);

#endif /* ifndef I2C_INT_MASTER_H */
