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

#ifndef SERIAL_COMMS_H
#define SERIAL_COMMS_H

typedef void *xComPortHandle;

typedef enum
{
    UART_0  = 0,
    UART_1,
    NUMBER_OF_UART
} Uart_t;

typedef enum
{
    serNO_PARITY,
    serODD_PARITY,
    serEVEN_PARITY,
    serMARK_PARITY,
    serSPACE_PARITY
} eParity;

typedef enum
{
    serSTOP_1,
    serSTOP_2
} eStopBits;

typedef enum
{
    serBITS_5,
    serBITS_6,
    serBITS_7,
    serBITS_8,
    serBITS_9
} eDataBits;


#define TX_BUFFER_SIZE  7

xComPortHandle xSerialPortInit(Uart_t ePort,
                               unsigned long ulWantedBaud,
                               eParity eWantedParity,
                               eDataBits eWantedDataBits,
                               eStopBits eWantedStopBits,
                               unsigned portBASE_TYPE uxBufferLength);

uint8_t tx_pop(uint8_t *b, Uart_t uart);
void rx_push(uint8_t b, Uart_t uart);
void rx_flush(Uart_t uart);
uint8_t rx_pop(uint8_t  *b, Uart_t  uart);
void Uart_Send_Buffer(uint8_t  *ptr, uint8_t size, Uart_t uart);
void vSerialClose(xComPortHandle xPort);

#endif /* ifndef SERIAL_COMMS_H */
