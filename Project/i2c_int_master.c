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
#define ACK_DELAY_BIT  50 // ~6mSn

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

volatile I2CState_t i2c_state = I2C_IDLE;
volatile uint8_t sender_index;
volatile uint8_t sender_count;
volatile uint8_t receiver_count;
volatile uint8_t receiver_index;
volatile uint8_t sender_buffer[8];
volatile uint8_t receiver_buffer[8];
volatile uint8_t sender_byte;
volatile uint8_t i2c_byte;
volatile uint8_t bit_index;
volatile uint8_t ack_delay;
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
        TIMER3_CFG |= 0x02; // mode auto reload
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
    portENTER_CRITICAL();
    TIMER3_CFG &= ~0x01; // dsb
    switch(i2c_state)
    {
        case I2C_START:
            if(!clock_flag)
            {
                clock_flag = true;
                SET_SDA();
                SET_SCL();
            }
            else
            {
                clock_flag = false;
                CLR_SDA();
                receiver_index = 0;
                sender_index = 1;
                if(sender_count)
                {
                    sender_byte = sender_buffer[0];
                    i2c_state = I2C_SENDER;
                }
                else if(receiver_count)
                {
                    receiver_buffer[0] = 0;
                    i2c_state = I2C_RECEIVER;
                }
                else
                {
                    i2c_state = I2C_IDLE;
                }
            }
            break;
        case I2C_SENDER:
            if(!clock_flag)
            {
                clock_flag = true;
                CLR_SCL();
                if(++bit_index > 8)
                {
                    bit_index = 0;
                    ack_delay = 0;
                    i2c_state = I2C_GACK;
                }
                else
                {
                    if(sender_byte & 0x80)
                    {
                        SET_SDA();
                    }
                    else
                    {
                        CLR_SDA();
                    }
                    sender_byte <<= 1;
                }
            }
            else
            {
                clock_flag = false;
                SET_SCL();
            }
            break;
        case I2C_RECEIVER:
            if(!clock_flag)
            {
                CLR_SCL();
                clock_flag = true;
                if(++bit_index > 8)
                {
                    bit_index = 0;
                    receiver_buffer[receiver_index] = i2c_byte;
                    clock_flag = false;
                    if(++receiver_index < receiver_count)
                    {
                        i2c_state = I2C_ACK;
                    }
                    else
                    {
                        i2c_state = I2C_NACK;
                    }
                }
            }
            else
            {
                if(bit_index == 1 && SDA())
                {
                    i2c_byte |= 1;
                    if(++ack_delay > ACK_DELAY_BIT)
                    {
                        clock_flag = false;                        
                        SET_SCL();
                    }
                }
                else
                {
                    clock_flag = false;
                    i2c_byte <<= 1;
                    SET_SCL();
                    if(SDA())
                    {
                        i2c_byte |= 1;
                    }
                }
            }
            break;
        case I2C_GACK:
            if(bit_index == 0)
            {
                IN_SDA();
                SET_SCL();
                bit_index = 1;
                ack_delay = 0;
            }
            if(bit_index == 1)
            {                
                if(!SDA())
                {
                    bit_index = 2;
                }
                else if(++ack_delay > ACK_DELAY_BIT)
                {
                    bit_index = 0;
                    i2c_state = I2C_STOP;
                }
                CLR_SCL();
            }
            else if(bit_index == 2)
            {
                CLR_SCL();
                OUT_SDA();
                CLR_SDA();
                bit_index = 3;
            }
            else if(bit_index == 3)
            {
                bit_index = 4;
            }
            else if(bit_index == 4)
            {
                bit_index = 0;
                clock_flag = false;
                if(sender_index < sender_count)
                {
                    sender_byte = sender_buffer[sender_index++];
                    i2c_state = I2C_SENDER;
                }
                else if(receiver_count)
                {
                    IN_SDA();
                    i2c_state = I2C_RECEIVER;
                }
                else
                {
                    i2c_state = I2C_STOP;
                }
                CLR_SCL();
            }
            break;
        case I2C_ACK:
            if(bit_index == 0)
            {
                bit_index = 1;
                OUT_SDA();
                CLR_SDA();
            }
            else if(bit_index == 1)
            {
                SET_SCL();
                bit_index = 2;
            }
            else if(bit_index == 2)
            {
                CLR_SCL();
                ack_delay = 0;
                bit_index = 3;
            }
            else if(bit_index == 3)
            {
                IN_SDA();
                clock_flag = false;
                bit_index = 0;
                i2c_state = I2C_RECEIVER;
            }
            break;
        case I2C_NACK:
            if(bit_index == 0)
            {
                bit_index = 1;
                OUT_SDA();
                SET_SDA();
            }
            else if(bit_index == 1)
            {
                SET_SCL();
                bit_index = 2;
            }
            else if(bit_index == 2)
            {
                CLR_SCL();
                bit_index = 3;
            }
            else if(bit_index == 3)
            {
                SET_SCL();
                bit_index = 0;
                clock_flag = false;
                i2c_state = I2C_STOP;
            }
            break;
        case I2C_STOP:
            clock_flag = false;
            if(bit_index == 0)
            {
                CLR_SCL();
                OUT_SDA();
                CLR_SDA();
                bit_index = 1;
            }
            else if(bit_index == 1)
            {
                SET_SCL();
                bit_index = 2;
            }
            else if(bit_index == 2)
            {
                SET_SDA();
                bit_index = 0;
                i2c_state = I2C_IDLE;
            }
            break;
        case I2C_IDLE:
        default:
            break;
    }
    IRCON2 &= ~0x10; // INT CLR
    TIMER3_CFG |= 0x01; // re-enb
    portEXIT_CRITICAL();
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
    Delay(1);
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

    while(i2c_state != I2C_IDLE);

    sender_buffer[0] = (deviceAddr & 0xFE);

    for(i = 0; i < lengthOfData; i++)
    {
        sender_buffer[i + 1] = dataSource[i];
    }
    sender_count = lengthOfData + 1;
    receiver_count = 0;

    i2c_state = I2C_START;
    while(i2c_state != I2C_IDLE);
}

/*-----------------------------------------------------------*/

void vI2CMasterReadData(uint8_t deviceAddr, uint8_t *target, uint8_t lengthOfData)
{
    uint8_t i;

    while(i2c_state != I2C_IDLE);

    sender_buffer[0] = (deviceAddr | 0x1);
    sender_count = 1;
    receiver_count = lengthOfData;

    i2c_state = I2C_START;
    while(i2c_state != I2C_IDLE);

    for(i = 0; i < lengthOfData; i++)
    {
        target[i] = receiver_buffer[i];
    }


    // while(i2c_state != I2C_IDLE);
    // sender_buffer[0] = (deviceAddr & 0xFE);
    // for(i = 0; i < lengthOfData; i++)
    // {
    //     sender_buffer[i + 1] = receiver_buffer[i];
    // }
    // sender_count = lengthOfData + 1;
    // receiver_count = 0;
    // i2c_state = I2C_START;
    // while(i2c_state != I2C_IDLE);

    // Start();
    // if(SendByteAndGetNACK(deviceAddr | 0x01))
    // {
    //     Stop();
    //     return;
    // }

    // for(i = 0; i < lengthOfData; i++)
    // {
    //     target[i] = ReceiveByte();
    //     if(i == (lengthOfData - 1))
    //     {
    //         break;
    //     }
    //     Respond(ACK);
    // }

    // Respond(NACK);
    // Stop();
}

/*-----------------------------------------------------------*/

void vI2CMasterClose(void)
{

}

/*-----------------------------------------------------------*/





