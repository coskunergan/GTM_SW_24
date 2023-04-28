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
        REG_DATA |= 0x10; // SDA PullUp Enb
        REG_ADDR = 0x1B;
        REG_DATA |= 0x20; // sCL PullUp Enb
        REG_ADDR = 0x27;
        REG_DATA &= ~0x01;// SDA Touch Disable
        TRISE |= 0x10;
        REG_ADDR = 0x27;
        REG_DATA &= ~0x02; // SCL Touch Disable
        TRISE |= 0x20;
        REG_ADDR = 0x34;
        REG_DATA |= 0x10; // ChA Hw IIC
#else
        //PC4
        //PC5
        REG_ADDR = 0x19;
        REG_DATA |= 0x10; // SDA PullUp Enb
        REG_ADDR = 0x19;
        REG_DATA |= 0x20; // SCL PullUp Enb
        REG_ADDR = 0x26;
        REG_DATA &= ~0x40; // SDA Touch Disable
        TRISC |= 0x10;
        REG_ADDR = 0x26;
        REG_DATA &= ~0x80;// SCL Touch Disable
        TRISC |= 0x20;
        REG_ADDR = 0x34;
        REG_DATA &= ~0x10; // ChB Hw IIC
#endif
        vI2CSlaveAddrSet(0xFF);
        IICSTAT = 0x00;
        IICCON |= 0x01;
        IICCON &= ~0x02;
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


// void send_debug(uint8_t dta)
// {
//     TRISA &= (~0x01);
//     PA0 = 0;
//     PE0 = 0;
//     for(volatile uint8_t t = 0 ; t < 10; t++);
//     for(uint8_t i = 0 ; i < 8; i++)
//     {
//         if(dta & 0x80)
//         {
//             PA0 = 1;
//         }
//         else
//         {
//             PA0 = 0;
//         }
//         dta <<= 1;
//         PE0 = 1;
//         for(volatile uint8_t t = 0 ; t < 10; t++);
//         PE0 = 0;
//         for(volatile uint8_t t = 0 ; t < 10; t++);
//     }
//     PA0 = 0;
// }

/*-----------------------------------------------------------*/

void vI2CISR(void) interrupt(10)
{
    uint8_t temp;
    uint8_t ucOriginalSFRPage;
    portBASE_TYPE xHigherPriorityTaskWoken = pdFALSE;

    portENTER_CRITICAL();
    PE0 = 1;// TEST
    {
        ucOriginalSFRPage = SFRPAGE;
        IRCON1 &= ~0x08; // INT CLR
        if(IICSTAT & 0x02)
        {
            IICSTAT &= ~0x02;
        }
        if((IICSTAT & 0x10) == 0)// ADR or DTA
        {
            I2CSlaveReceivedBufferIndex = 0;
            I2CSlaveTransmidBufferIndex = 0;

            if(IICSTAT & 0x20)
            {
                if(xQueueReceiveFromISR(xSlaveTransmidQueue, &temp, &xHigherPriorityTaskWoken) == (portBASE_TYPE) pdTRUE)
                {
                    IICBUF = temp;
                }
                ++I2CSlaveTransmidBufferIndex;
                IICCON |= 0x04;
            }
            else
            {
                temp = IICBUF;
            }
        }
        else // DTA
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
            else // WR
            {
                if(IICSTAT & 0x08) // BF
                {
                    temp = IICBUF;
                    //send_debug(temp);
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
        if(IICSTAT & 0x01) // conflict WR
        {
            IICSTAT &= ~0x01;
#if I2C_PORT  == 1
            REG_ADDR = 0x34;
            REG_DATA &= ~0x10;
            SET_PE5_IO_OUT;
            PE5 = 0;
            for(volatile int i = 0; i < 11; i++);// ~50uS 12MHz
            PE5 = 1;
            TRISE |= 0x20;
            REG_ADDR = 0x34;
            REG_DATA |= 0x10;
#else
            REG_ADDR = 0x34;
            REG_DATA |= 0x10;
            SET_PC5_IO_OUT;
            PC5 = 0;
            for(volatile int i = 0; i < 32; i++) // ~250uS 12Mhz
            {
                if(!PC4)
                {
                    break;
                }
            }
            PC5 = 1;
            TRISC |= 0x20;
            REG_ADDR = 0x34;
            REG_DATA &= ~0x10;
#endif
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


