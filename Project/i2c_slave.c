/*
 *  Slave I2C Library
 *
 *  Created on: Agu 22, 2022
 *
 *  Author: Coskun ERGAN
 */


/* BASIC INTERRUPT DRIVEN I2C PORT DRIVER FOR DEMO PURPOSES */
#include <stdlib.h>
#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"
#include "semphr.h"
#include "i2c_slave.h"

//#define I2C_PORT 1 // PE4/5
#define I2C_PORT 0 // PC4/5

QueueHandle_t xSlaveReceivedQueue;
QueueHandle_t xSlaveTransmidQueue;

static uint8_t I2CSlaveTransmidBufferIndex;
static uint8_t I2CSlaveReceivedBufferIndex;
static uint8_t I2CTransmitedBufferSize;
static uint8_t I2CReceivedBufferSize;

extern SemaphoreHandle_t xSlaveReceivedSemaphore;
extern SemaphoreHandle_t xSlaveTransmidSemaphore;

void vI2CSlaveAddrSet(uint8_t adr);

/*-----------------------------------------------------------*/

void xI2CSlaveInitMinimal(unsigned portBASE_TYPE uxRxQueueLength, unsigned portBASE_TYPE uxTxQueueLength)
{
    uint8_t ucOriginalSFRPage;

    ucOriginalSFRPage = SFRPAGE;

    portENTER_CRITICAL();
    {
        SFRPAGE = 0;
        I2CSlaveReceivedBufferIndex = 0;
        I2CSlaveTransmidBufferIndex = 0;

        I2CReceivedBufferSize = uxRxQueueLength;
        I2CTransmitedBufferSize = uxTxQueueLength;

        xSlaveReceivedQueue = xQueueCreate(uxRxQueueLength, (unsigned portBASE_TYPE) sizeof(uint8_t));
        xSlaveTransmidQueue = xQueueCreate(uxTxQueueLength, (unsigned portBASE_TYPE) sizeof(uint8_t));

        EA = 0;
        IPL1 |= 0x08;
        IRCON1 &= ~0x08;
        REG_ADDR = 0x50;
        REG_DATA = 0x02;

#if I2C_PORT  == 1
        //PE4
        //PE5
        REG_ADDR = 0x1B;
        REG_DATA |= 0x10;
        REG_ADDR = 0x1B;
        REG_DATA |= 0x20;
        REG_ADDR = 0x27;
        REG_DATA &= ~0x01;
        TRISE |= 0x10;
        REG_ADDR = 0x27;
        REG_DATA &= ~0x02;
        TRISE |= 0x20;
        REG_ADDR = 0x34;
        REG_DATA &= ~(0x10);
        REG_DATA |= (0x10 & (1 << 4));
#else
        //PC4
        //PC5
        REG_ADDR = 0x19;
        REG_DATA |= 0x10;
        REG_ADDR = 0x19;
        REG_DATA |= 0x20;
        REG_ADDR = 0x26;
        REG_DATA &= ~0x40;
        TRISC |= 0x10;
        REG_ADDR = 0x26;
        REG_DATA &= ~0x80;
        TRISC |= 0x20;
        REG_ADDR = 0x34;
        REG_DATA &= ~(0x10);
#endif
        vI2CSlaveAddrSet(0xFF);
        IICSTAT = 0x00;
        IICCON |= 0x01;
        IICCON |= 0x02;
        IICCON |= 0x04;
        IICCON &= (~0x08);
        IICCON |= (0x10);
        IEN1 |= 0x08;
        EA = 1;
    }
    portEXIT_CRITICAL();

    SFRPAGE = ucOriginalSFRPage;
}
/*-----------------------------------------------------------*/

void vI2CISR(void) interrupt(10)
{
    uint8_t temp;
    uint8_t ucOriginalSFRPage;
    portBASE_TYPE xHigherPriorityTaskWoken = pdFALSE;

    portENTER_CRITICAL();
    PE0 = 1;// TEST
    for(volatile int i = 0; i < 2; i++);
    {
        ucOriginalSFRPage = SFRPAGE;
        IRCON1 &= ~0x08;
        if(IICSTAT & 0x02)
        {
            IICSTAT &= ~0x02;
        }
        if(IICSTAT & 0x01)
        {
            IICSTAT &= ~0x01;
            temp = IICBUF;
        }
        if((IICSTAT & 0x10) == 0)
        {
            I2CSlaveReceivedBufferIndex = 0;
            I2CSlaveTransmidBufferIndex = 0;

            if(IICSTAT & 0x20)
            {
                if(xQueueReceiveFromISR(xSlaveTransmidQueue, &temp, &xHigherPriorityTaskWoken) == (portBASE_TYPE) pdTRUE)
                {
                    IICBUF = temp;
                }
                IICCON |= 0x04;
                ++I2CSlaveTransmidBufferIndex;
            }
            else
            {
                temp = IICBUF;
            }
        }
        else
        {
            if(IICSTAT & 0x20)// RW
            {
                if(xQueueReceiveFromISR(xSlaveTransmidQueue, &temp, &xHigherPriorityTaskWoken) == (portBASE_TYPE) pdTRUE)
                {
                    IICBUF = temp;
                }
                IICCON |= 0x04;
                ++I2CSlaveTransmidBufferIndex;
                if(I2CSlaveTransmidBufferIndex >= I2CTransmitedBufferSize)
                {
                    I2CSlaveTransmidBufferIndex = 0;
                    xSemaphoreGiveFromISR(xSlaveTransmidSemaphore, &xHigherPriorityTaskWoken);
                }
            }
            else
            {
                if(IICSTAT & 0x08) // BF
                {
                    temp = IICBUF;
                    xQueueSendFromISR(xSlaveReceivedQueue, &temp, &xHigherPriorityTaskWoken);
                    if(++I2CSlaveReceivedBufferIndex >= I2CReceivedBufferSize)
                    {
                        I2CSlaveReceivedBufferIndex = 0;
                        xSemaphoreGiveFromISR(xSlaveReceivedSemaphore, &xHigherPriorityTaskWoken);
                    }
                }
                // else
                // {
                //     if(I2CSlaveTransmidBufferIndex >= I2CTransmitedBufferSize)
                //     {
                //         I2CSlaveTransmidBufferIndex = 0;
                //         xSemaphoreGiveFromISR(xSlaveTransmidSemaphore, &xHigherPriorityTaskWoken);
                //     }
                // }
            }
        }
        IICCON |= 0x04;
        if(xHigherPriorityTaskWoken)
        {
            portYIELD();
        }
        SFRPAGE = ucOriginalSFRPage;
    }
    PE0 = 0;// TEST
    portEXIT_CRITICAL();
}

/*-----------------------------------------------------------*/

void vI2CSlaveAddrSet(uint8_t adr)
{
    IICADD = adr << 1;
}

/*-----------------------------------------------------------*/

uint8_t vI2CSlaveAddrGet(void)
{
    return IICADD >> 1;
}

/*-----------------------------------------------------------*/

void vI2CSlaveClose(void)
{

}

/*-----------------------------------------------------------*/


