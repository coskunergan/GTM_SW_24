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

#define SET_SDA()   DATAE |= 0x02
#define CLR_SDA()   DATAE &= ~0x02
#define OUT_SDA()   /*SET_PE1_PU_ON;*/SET_PE1_IO_OUT
#define IN_SDA()    /*SET_PE1_PU_ON;*/SET_PE1_IO_IN
#define SDA()       (DATAE & 0x02)

#define SET_SCL()   DATAE |= 0x04
#define CLR_SCL()   DATAE &= ~0x04
#define OUT_SCL()   /*SET_PE2_PU_ON;*/SET_PE2_IO_OUT
#define IN_SCL()    /*SET_PE2_PU_ON;*/SET_PE2_IO_IN
#define SCL()       (DATAE & 0x04)

#define NACK    1
#define ACK     0

void xI2CMasterInitMinimal( void );
void vI2CMasterWriteData(uint8_t deviceAddr, uint8_t *dataSource, uint8_t lengthOfData);
void vI2CMasterReadData(uint8_t deviceAddr, uint8_t *target, uint8_t lengthOfData);
void vI2CMasterClose( void );

#endif /* ifndef I2C_INT_MASTER_H */
