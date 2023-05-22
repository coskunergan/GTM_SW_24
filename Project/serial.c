/*
 * FreeRTOS V202112.00
 * Copyright (C) 2020 Amazon.com, Inc. or its affiliates.  All Rights Reserved.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of
 * this software and associated documentation files (the "Software"), to deal in
 * the Software without restriction, including without limitation the rights to
 * use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of
 * the Software, and to permit persons to whom the Software is furnished to do so,
 * subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS
 * FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
 * COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
 * IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
 * CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 *
 * https://www.FreeRTOS.org
 * https://aws.amazon.com/freertos
 *
 */


/* BASIC INTERRUPT DRIVEN SERIAL PORT DRIVER FOR DEMO PURPOSES */
#include <stdlib.h>
#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"
#include "serial.h"

// static QueueHandle_t xRxedChars0;
// static QueueHandle_t xCharsForTx0;

// static QueueHandle_t xRxedChars1;
// static QueueHandle_t xCharsForTx1;

static uint8_t xdata txBuffer[NUMBER_OF_UART][TX_BUFFER_SIZE];
static uint8_t xdata txstart[NUMBER_OF_UART] = {0, 0};
static uint8_t xdata txend[NUMBER_OF_UART] = {0, 0};

/*-----------------------------------------------------------*/

xComPortHandle xSerialPortInit(Uart_t ePort,
                               unsigned long ulWantedBaud,
                               eParity eWantedParity,
                               eDataBits eWantedDataBits,
                               eStopBits eWantedStopBits,
                               unsigned portBASE_TYPE uxBufferLength)
{
    unsigned char ucOriginalSFRPage;

    (void)eWantedStopBits;
    (void)eWantedParity;

    portENTER_CRITICAL();
    {
        ucOriginalSFRPage = SFRPAGE;
        SFRPAGE = 0;

        switch(ePort)
        {
            case UART_0:
                //IPL2 |= 0x04;
                IRCON2 &= ~0x04;
                REG_ADDR = 0x34;
                REG_DATA &= ~(0x60);
                REG_DATA |= (0x60 & (1 << 5));
                REG_ADDR = 0x1B;
                REG_DATA |= 0x10;
                REG_ADDR = 0x1B;
                REG_DATA |= 0x20;
                REG_ADDR = 0x27;
                REG_DATA &= ~0x01;
                TRISE |= 0x10;
                REG_ADDR = 0x27;
                REG_DATA &= ~0x02;
                TRISE &= ~0x20;
                UART0_BDL = (24000000UL / (16UL * ulWantedBaud));
                UART0_CON2 = ((uint8_t)((uint16_t)(24000000UL / (16UL * ulWantedBaud)) >> 8) & 0x03);
                UART0_CON2 |= (0x08);
                UART0_CON2 |= (0x04);
                UART0_CON1 |= (0x40);
                UART0_CON1 &= (~0x10);
                //UART0_CON1 |= (0x20); // rx OFF
                UART0_CON1 &= ~(0x20);
                UART0_CON1 |= (0x08);
                UART0_CON1 &= (~0x02);
                UART0_CON1 &= (~0x04);
                UART0_CON1 |= (((eWantedDataBits == serBITS_9) ? 1 : 0) << 2);// 9 bit
                UART0_CON1 &= (~0x01);
                UART0_STATE &= ((~0x08) & (~0x10));
                IEN2 |= 0x04;
                break;
            case UART_1:
                //IPL2 |= 0x08;
                IRCON2 &= ~0x08;
                REG_ADDR = 0x19;
                REG_DATA |= 0x40;
                REG_ADDR = 0x19;
                REG_DATA |= 0x80;
                REG_ADDR = 0x52;
                REG_DATA &= ~0x04;
                TRISC |= 0x40;
                REG_ADDR = 0x52;
                REG_DATA &= ~0x08;
                TRISC &= ~0x80;
                UART1_BDL = (24000000UL / (16UL * ulWantedBaud));
                UART1_CON2 = ((uint8_t)((uint16_t)(24000000UL / (16UL * ulWantedBaud)) >> 8) & 0x03);
                UART1_CON2 |= (0x08);
                UART1_CON2 |= (0x04);
                UART1_CON1 |= (0x40);
                UART1_CON1 &= (~0x10);
                UART1_CON1 &= ~(0x20);
                //UART1_CON1 |= (0x20); // rx OFF
                UART1_CON1 |= (0x08);
                UART1_CON1 &= (~0x02);
                UART1_CON1 &= (~0x04);
                UART1_CON1 |= (((eWantedDataBits == serBITS_9) ? 1 : 0) << 2);// 9 bit
                UART1_CON1 &= (~0x01);
                UART1_STATE &= ((~0x08) & (~0x10));
                IEN2 |= 0x08;
                break;
            default:
                break;
        }
        SFRPAGE = ucOriginalSFRPage;
    }
    portEXIT_CRITICAL();

    /* Unlike some ports, this serial code does not allow for more than one
    com port.  We therefore don't return a pointer to a port structure and can
    instead just return NULL. */
    return NULL;
}

/*-----------------------------------------------------------*/

void vSerialISR0(void) interrupt(17)
{
    static unsigned char xdata temp = 0;
    portBASE_TYPE xHigherPriorityTaskWoken = pdFALSE;

    /* 8051 port interrupt routines MUST be placed within a critical section
    if taskYIELD() is used within the ISR! */

    portENTER_CRITICAL();
    {
        IRCON2 &= ~0x04;
        if(UART0_STATE & 0x08)
        {
            /* Get the character and post it on the queue of Rxed characters.
            If the post causes a task to wake force a context switch if the woken task
            has a higher priority than the task we have interrupted. */
            temp = UART0_BUF;
            UART0_STATE = 0x17;
            // xQueueSendFromISR(xRxedChars0, &cChar, &xHigherPriorityTaskWoken);
        }
        if(UART0_STATE & 0x01)
        {
            UART0_STATE = 0x1E;
        }
        if(UART0_STATE & 0x02)
        {
            UART0_STATE = 0x1D;
        }
        if(UART0_STATE & 0x04)
        {
            UART0_STATE = 0x1B;
        }
        if(UART0_STATE & 0x10)
        {
            UART0_STATE = 0x0F;
            if(tx_pop(&temp, UART_0) == 1)
            {
                UART0_BUF = temp;
                UART0_STATE |= 0x20;
                for(uint8_t i = 0; i < 8; i++)
                {
                    if(temp & 1)
                    {
                        UART0_STATE ^= 0x20; // calc. parity
                    }
                    temp >>= 1;
                }
            }
        }
    }
    portEXIT_CRITICAL();
}

/*-----------------------------------------------------------*/

void vSerialISR1(void) interrupt(18)
{
    static unsigned char xdata temp = 0;
    portBASE_TYPE xHigherPriorityTaskWoken = pdFALSE;

    /* 8051 port interrupt routines MUST be placed within a critical section
    if taskYIELD() is used within the ISR! */

    portENTER_CRITICAL();
    {
        IRCON2 &= ~0x08;
        if(UART1_STATE & 0x08)
        {
            /* Get the character and post it on the queue of Rxed characters.
            If the post causes a task to wake force a context switch if the woken task
            has a higher priority than the task we have interrupted. */
            temp = UART1_BUF;
            UART1_STATE = 0x17;
        }
        if(UART1_STATE & 0x01)
        {
            UART1_STATE = 0x1E;
        }
        if(UART1_STATE & 0x02)
        {
            UART1_STATE = 0x1D;
        }
        if(UART1_STATE & 0x04)
        {
            UART1_STATE = 0x1B;
        }
        if(UART1_STATE & 0x10)
        {
            UART1_STATE = 0x0F;
            if(tx_pop(&temp, UART_1) == 1)
            {
                UART1_BUF = temp;
                UART1_STATE |= 0x20;
                for(uint8_t i = 0; i < 8; i++)
                {
                    if(temp & 1)
                    {
                        UART1_STATE ^= 0x20; // calc. parity
                    }
                    temp >>= 1;
                }
            }
        }
    }
    portEXIT_CRITICAL();
}


/****************************************************************************/
uint8_t tx_state(Uart_t uart)
{
    if(txend[uart] == txstart[uart])
    {
        return 0;
    }
    return 1;
}
/****************************************************************************/
uint8_t tx_pop(uint8_t *b, Uart_t uart)
{
    if(txend[uart] == txstart[uart])
    {
        return 0;
    }
    *b = txBuffer[uart][txstart[uart]];
    txstart[uart]++;
    if(txstart[uart] == TX_BUFFER_SIZE)
    {
        txstart[uart] = 0;
    }
    return 1;
}
/****************************************************************************/
void tx_push(uint8_t b, Uart_t uart)
{
    txBuffer[uart][txend[uart]] = b;
    txend[uart]++;
    if(txend[uart] == TX_BUFFER_SIZE)
    {
        txend[uart] = 0;
    }
}
/****************************************************************************/
void Uart_Send_Buffer(uint8_t *ptr, uint8_t size, Uart_t uart)
{
    uint8_t temp;
    if(tx_state(uart) == 0)
    {
        switch(uart)
        {
            case UART_0:
                UART0_STATE = 0x0F;
                UART0_BUF = *ptr;
                temp = *ptr++;
                UART0_STATE |= 0x20;
                for(uint8_t i = 0; i < 8; i++)
                {
                    if(temp & 1)
                    {
                        UART0_STATE ^= 0x20; // calc. parity
                    }
                    temp >>= 1;
                }
                break;
            case UART_1:
                UART1_STATE = 0x0F;
                UART1_BUF = *ptr;
                temp = *ptr++;
                UART1_STATE |= 0x20;
                for(uint8_t i = 0; i < 8; i++)
                {
                    if(temp & 1)
                    {
                        UART1_STATE ^= 0x20; // calc. parity
                    }
                    temp >>= 1;
                }
                break;
            default:
                break;
        }
        while(--size)
        {
            tx_push(*ptr++, uart);
        }
    }
    else
    {
        while(size--)
        {
            tx_push(*ptr++, uart);
        }
    }
}

/*-----------------------------------------------------------*/

void vSerialClose(xComPortHandle xPort)
{
    /* Not implemented in this port. */
    (void) xPort;
}

/*-----------------------------------------------------------*/





