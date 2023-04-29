/*
 *  Master I2C INT Library
 *
 *  Created on: Apr 28, 2023
 *
 *  Author: Coskun ERGAN
 */


#include <stdlib.h>
#include <stdbool.h>
#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"
#include "i2c_int_master.h"

#define I2C_BIT_DELAY_US 100
#define ACK_DELAY_BIT  30

volatile uint8_t sender_byte;
volatile uint8_t sender_bit_index;
volatile uint8_t ack_delay;
volatile bool ack_fail = false;
volatile bool sender_flag = false;
volatile bool busy_flag = false;
volatile bool clock_flag = false;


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
        // Timer3 Init
        IPL2 |= 0x10;
        IRCON2 &= ~0x10;
        TIMER3_CFG &= ~0x04;// div 0
        TIMER3_CFG |= 0x02; // mode 1
        TIMER3_SET_H = (uint16_t)((uint16_t)((I2C_BIT_DELAY_US * 1.0) * ((2.0)))) >> 8;
        TIMER3_SET_L = ((uint16_t)((I2C_BIT_DELAY_US * 1.0) * ((2.0))));
        IEN2 |= 0x10;
        TIMER3_CFG |= 0x01; // enb
    }
    portEXIT_CRITICAL();

    SFRPAGE = ucOriginalSFRPage;
}

/*-----------------------------------------------------------*/

void Timer3_ISR(void) interrupt(19)
{
    static uint8_t xdata addr_bak = 0;
    addr_bak = REG_ADDR;
    IRCON2 &= ~0x10; // INT CLR
    if(sender_flag)
    {
        if(!clock_flag)
        {
            clock_flag = true;
            switch(sender_bit_index)
            {
                case 8:
                    CLR_SCL();
                    ack_delay = 0;
                    ++sender_bit_index;
                    IN_SDA();
                    break;
                case 9:
                    CLR_SDA();
                    OUT_SDA();
                    CLR_SCL();
                    clock_flag = false;
                    sender_bit_index = 0;
                    sender_flag = false;                   
                    break;
                default:
                    CLR_SCL();
                    if(sender_byte & 0x80)
                    {
                        SET_SDA();
                    }
                    else
                    {
                        CLR_SDA();
                    }
                    sender_byte <<= 1;                    
                    ++sender_bit_index;
                    break;
            }            
        }
        else
        {
            clock_flag = false;
            SET_SCL();
            if(sender_bit_index == 9)
            {                
                if(!SDA())
                {
                    ack_fail = false;                
                }
                else if(++ack_delay > ACK_DELAY_BIT)
                {
                    ack_fail = true;
                }
                else // wait
                {
                    clock_flag = true;
                }
            }
        }
    }
    REG_ADDR = addr_bak;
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

    while(sender_flag);
    sender_byte = dataToSend;
    sender_flag = true;
    while(sender_flag);
    // for(i = 0; i < 8; i++)
    // {
    //     CLR_SCL();
    //     Delay(1);
    //     if(dataToSend & 0x80)
    //     {
    //         SET_SDA();
    //     }
    //     else
    //     {
    //         CLR_SDA();
    //     }
    //     Delay(1);
    //     SET_SCL();
    //     Delay(1);
    //     dataToSend <<= 1;
    // }
    // Delay(1);
    // CLR_SCL();
    // Delay(1);
    // IN_SDA();
    // Delay(1);
    // SET_SCL();
    // Delay(1);

    // i = 120;
    // while((--i) && SDA())
    // {
    //     Delay(1);
    // }

    // CLR_SCL();
    // Delay(1);
    // CLR_SDA();
    // OUT_SDA();
    // Delay(1);
    return (ack_fail);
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





