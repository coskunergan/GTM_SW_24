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

volatile I2CState_t i2c_state = I2C_IDLE;
volatile uint8_t i2c_addres;
volatile uint8_t sender_index;
volatile uint8_t sender_count;
volatile uint8_t receiver_count;
volatile uint8_t receiver_index;
volatile uint8_t *sender_ptr;
volatile uint8_t *receiver_ptr;
volatile uint8_t sender_byte;
volatile uint8_t i2c_byte;
volatile uint8_t bit_index;
volatile uint8_t delay_cnt;
volatile uint8_t i2c_tick_ms;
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
            if(bit_index == 0)
            {
                bit_index = 1;
                SET_SDA();
                SET_SCL();
            }
            else if(bit_index == 1)
            {
                bit_index = 2;
                CLR_SDA();
            }
            else if(bit_index == 2)
            {
                bit_index = 0;
                CLR_SCL();
                receiver_index = 0;
                sender_index = 1;
                if(sender_count)
                {
                    sender_byte = i2c_addres;
                    i2c_state = I2C_SENDER;
                }
                else if(receiver_count)
                {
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
                    delay_cnt = 0;
                    IN_SDA();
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
                if(bit_index == 0)
                {
                    if(++delay_cnt < CLK_STRETCHING_DELAY_BIT)
                    {
                        clock_flag = false;
                    }
                    else
                    {
                        ++bit_index;
                    }
                }
                else if(++bit_index > 8)
                {
                    bit_index = 0;
                    *receiver_ptr = i2c_byte;
                    receiver_ptr++;
                    clock_flag = false;
                    if(++receiver_index < receiver_count)
                    {
                        CLR_SDA();
                        OUT_SDA();
                        i2c_state = I2C_ACK;
                    }
                    else
                    {
                        SET_SDA();
                        OUT_SDA();
                        i2c_state = I2C_NACK;
                    }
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
            break;
        case I2C_GACK:
            if(bit_index == 0)
            {
                SET_SCL();
                bit_index = 1;
                delay_cnt = 0;
            }
            else if(bit_index == 1)
            {
                if(!SDA())
                {
                    bit_index = 2;
                }
                else if(++delay_cnt > ACK_DELAY_BIT)
                {
                    bit_index = 0;
                    i2c_state = I2C_STOP;
                }
                CLR_SCL();
            }
            else if(bit_index == 2)
            {
                bit_index = 0;
                clock_flag = false;
                if(sender_index < sender_count)
                {
                    sender_byte = *sender_ptr++;
                    ++sender_index;
                    OUT_SDA();
                    i2c_state = I2C_SENDER;
                }
                else if(receiver_count)
                {
                    IN_SDA();
                    i2c_state = I2C_RECEIVER;
                }
                else
                {
                    OUT_SDA();
                    i2c_state = I2C_STOP;
                }
                CLR_SCL();
            }
            break;
        case I2C_ACK:
            if(bit_index == 0)
            {
                SET_SCL();
                bit_index = 1;
            }
            else if(bit_index == 1)
            {
                CLR_SCL();
                IN_SDA();
                clock_flag = false;
                delay_cnt = 0;
                bit_index = 0;
                i2c_state = I2C_RECEIVER;
            }
            break;
        case I2C_NACK:
            SET_SCL();
            i2c_state = I2C_STOP;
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
    //-------------------
    if(++i2c_tick_ms > (1000 / I2C_BIT_DELAY_US))
    {
        i2c_tick_ms = 0;
        Link_Tick_Ms();
    }
    //-------------------
    IRCON2 &= ~0x10; // INT CLR
    TIMER3_CFG |= 0x01; // re-enb
    portEXIT_CRITICAL();
    REG_ADDR = addr_bak;
}

/*-----------------------------------------------------------*/

void vI2CMasterWriteData(uint8_t deviceAddr, uint8_t *dataSource, uint8_t lengthOfData)
{
    uint8_t i;

    while(i2c_state != I2C_IDLE);

    i2c_addres = (deviceAddr & 0xFE);

    sender_ptr = dataSource;

    sender_count = lengthOfData + 1;

    receiver_count = 0;

    i2c_state = I2C_START;
}

/*-----------------------------------------------------------*/

void vI2CMasterReadData(uint8_t deviceAddr, uint8_t *target, uint8_t lengthOfData)
{
    uint8_t i;

    while(i2c_state != I2C_IDLE);

    i2c_addres = (deviceAddr | 0x1);

    sender_count = 1;
    receiver_count = lengthOfData;

    receiver_ptr = target;

    i2c_state = I2C_START;
}

/*-----------------------------------------------------------*/

void vI2CMasterClose(void)
{

}

/*-----------------------------------------------------------*/





