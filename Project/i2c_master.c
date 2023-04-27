/*
 *  Master I2C Library
 *
 *  Created on: Agu 22, 2022
 *
 *  Author: Coskun ERGAN
 */


#include <stdlib.h>
#include <stdbool.h>
#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"
#include "i2c_master.h"

/*-----------------------------------------------------------*/

void xI2CMasterInitMinimal(void)
{
    uint8_t ucOriginalSFRPage;

    ucOriginalSFRPage = SFRPAGE;

    portENTER_CRITICAL();
    {
        SFRPAGE = 0;
        OUT_SDA();
        OUT_SCL();
        SET_SDA();
        SET_SCL();
    }
    portEXIT_CRITICAL();

    SFRPAGE = ucOriginalSFRPage;
}

/*-----------------------------------------------------------*/

static void Delay(uint8_t time)// unit: 10us
{
    uint8_t a, b;
    for(b = time; b > 0; b--)
    {
        for(a = 31; a > 0; a--);
    }
}

/*-----------------------------------------------------------*/

static void Start()
{
    OUT_SDA();
    SET_SDA();
    SET_SCL();
    Delay(1);
    CLR_SDA();
    Delay(1);
    CLR_SCL();
    Delay(1);
}

/*-----------------------------------------------------------*/

static void Stop()
{
    CLR_SCL();
    OUT_SDA();
    CLR_SDA();
    Delay(1);
    SET_SCL();
    Delay(1);
    SET_SDA();
}

/*-----------------------------------------------------------*/

static uint8_t ReceiveByte()
{
    uint8_t i;
    uint8_t buffer = 0;

    IN_SDA();    
    Delay(1);
    i = 120;
    while((--i) && SDA())
    {
        Delay(1);
    }

    for(i = 0; i < 8; i++)
    {
        CLR_SCL();
        Delay(2);
        SET_SCL();
        Delay(2);
        if(SDA())
        {
            buffer |= 0x01;
        }
        if(i < 7)
        {
            buffer <<= 1;
        }
    }

    CLR_SCL();
    Delay(1);
    OUT_SDA();
    CLR_SDA();

    return (buffer);
}

/*-----------------------------------------------------------*/

static bool SendByteAndGetNACK(uint8_t dataToSend)
{
    uint8_t i;

    for(i = 0; i < 8; i++)
    {
        CLR_SCL();
        Delay(1);
        if(dataToSend & 0x80)
        {
            SET_SDA();
        }
        else
        {
            CLR_SDA();
        }
        Delay(1);
        SET_SCL();
        Delay(1);
        dataToSend <<= 1;
    }

    CLR_SCL();
    Delay(1);
    IN_SDA();
    Delay(1);
    SET_SCL();
    Delay(1);

    i = 120;
    while((--i) && SDA())
    {
        Delay(1);        
    }
    
    CLR_SCL();
    Delay(1);
    CLR_SDA();
    OUT_SDA();        
    Delay(1);
    return (i == 0);
}

/*-----------------------------------------------------------*/

static void Respond(uint8_t ACKSignal)
{
    OUT_SDA();
    CLR_SDA();
    CLR_SCL();
    if(ACKSignal)
    {
        SET_SDA();
    }
    else
    {
        CLR_SDA();
    }
    Delay(1);
    SET_SCL();
    Delay(2);
    CLR_SCL();
}

/*-----------------------------------------------------------*/

void vI2CMasterWriteData(uint8_t deviceAddr, uint8_t *dataSource, uint8_t lengthOfData)
{
    uint8_t i;

    Start();

    if(SendByteAndGetNACK(deviceAddr & ~0x01))
    {
        Stop();
        return;
    }

    for(i = 0; i < lengthOfData; i++)
    {
        if(SendByteAndGetNACK(dataSource[i]))
        {
            Stop();
            return;
        }
    }
    Stop();
}

/*-----------------------------------------------------------*/

void vI2CMasterReadData(uint8_t deviceAddr, uint8_t *target, uint8_t lengthOfData)
{
    uint8_t i;

    Start();
    if(SendByteAndGetNACK(deviceAddr | 0x01))
    {
        Stop();
        return;
    }

    for(i = 0; i < lengthOfData; i++)
    {
        target[i] = ReceiveByte();
        if(i == (lengthOfData - 1))
        {
            break;
        }
        Respond(ACK);
    }

    Respond(NACK);
    Stop();
}

/*-----------------------------------------------------------*/

void vI2CMasterClose(void)
{

}

/*-----------------------------------------------------------*/





