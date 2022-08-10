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

/*
 * Creates the demo application tasks, then starts the scheduler.  The WEB
 * documentation provides more details of the demo application tasks.
 *
 * Main. c also creates four other tasks:
 *
 * 1) vErrorChecks()
 * This only executes every few seconds but has the highest priority so is
 * guaranteed to get processor time.  Its main function is to check that all
 * the standard demo application tasks are still operational and have not
 * experienced any errors.  vErrorChecks() will toggle the on board LED
 * every mainNO_ERROR_FLASH_PERIOD milliseconds if none of the demo application
 * tasks have reported an error.  Should any task report an error at any time
 * the rate at which the on board LED is toggled is increased to
 * mainERROR_FLASH_PERIOD - providing visual feedback that something has gone
 * wrong.
 *
 * 2) vRegisterCheck()
 * This is a very simple task that checks that all the registers are always
 * in their expected state.  The task only makes use of the A register, so
 * all the other registers should always contain their initial values.
 * An incorrect value indicates an error in the context switch mechanism.
 * The task operates at the idle priority so will be preempted regularly.
 * Any error will cause the toggle rate of the on board LED to increase to
 * mainERROR_FLASH_PERIOD milliseconds.
 *
 * 3 and 4) vFLOPCheck1() and vFLOPCheck2()
 * These are very basic versions of the standard FLOP tasks.  They are good
 * at detecting errors in the context switch mechanism, and also check that
 * the floating point libraries are correctly built to be re-enterant.  The
 * stack restrictions of the 8051 prevent the use of the standard FLOP demo
 * tasks.
 */

/* Standard includes. */
#include <stdlib.h>

/* Scheduler includes. */
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

/* Application includes. */
#include "display.h"
#include "ctk_lib.h"
#include "key_handler.h"

static SemaphoreHandle_t xKeySemaphore;

static SemaphoreHandle_t xDisplaySemaphore;

static TouchKey_t key_press;

/*
 * Setup the Byd microcontroller for its fastest operation.
 */
static void prvSetupSystemClock(void);

/*
 * Setup the peripherals, including the on board LED.
 */
static void prvSetupHardware(void);

/*
 * Toggle the state of the on board LED.
 */
static void prvToggleOnBoardLED(void);

/*
 * See comments at the top of the file for details.
 */
static void vWdtClearTask(void *pvParameters);
static void vDisplayTask(void *pvParameters);
static void vProcces(void *pvParameters);
static void vKeyRunner(void *pvParameters);

/*-----------------------------------------------------------*/

/*
 * Starts all the other tasks, then starts the scheduler.
 */
void main(void)
{
    /* Initialise the hardware including the system clock and on board
    LED. */
    prvSetupHardware();

    xTaskCreate(vWdtClearTask, "WdtClearTask", configMINIMAL_STACK_SIZE, NULL, tskIDLE_PRIORITY, (TaskHandle_t *) NULL);

    xTaskCreate(vDisplayTask, "DispTask", configMINIMAL_STACK_SIZE, NULL, tskIDLE_PRIORITY, (TaskHandle_t *) NULL);

    xTaskCreate(vProcces, "Procces", configMINIMAL_STACK_SIZE, NULL, tskIDLE_PRIORITY, (TaskHandle_t *) NULL);

    xTaskCreate(vKeyRunner, "KeyRunner", configMINIMAL_STACK_SIZE, NULL, tskIDLE_PRIORITY, (TaskHandle_t *) NULL);

    /* Finally kick off the scheduler.  This function should never return. */
    vTaskStartScheduler();

    /* Should never reach here as the tasks will now be executing under control
    of the scheduler. */
}
/*-----------------------------------------------------------*/

/*
 * Setup the hardware prior to using the scheduler.  Most of the Byd
 * specific initialisation is performed here leaving standard 8052 setup
 * only in the driver code.
 */
static void prvSetupHardware(void)
{
    // Bor 0
    REG_ADDR = 0x2D;
    REG_DATA &= ~0x20;

    // WDT init
    EA = 0;
    IPL1 &= ~0x80;
    IRCON1 &= ~0x80;
    INT_PE_STAT = ~0x10;
    WDT_EN = 0;
    WDT_CTRL = 7;
    IEN1 |= 0x80;
    EA = 1;

    //Output pin init
    TRISC = 0;
    TRISH &= ~0x1;
    DATAH &= ~0x1;

    prvSetupSystemClock();
}
/*-----------------------------------------------------------*/

static void prvSetupSystemClock(void)
{
    volatile uint16_t delay;
    // Clock 12 MHz
    SYS_CLK_CFG &= ~(0x0E);
    SYS_CLK_CFG |= (0x0E & (4 << 1));
    SYS_CLK_CFG &= ~(0x01);
    delay = 10000;
    while(delay--);
}
/*-----------------------------------------------------------*/

static void prvToggleOnBoardLED(void)
{
    /* If the on board LED is on, turn it off and vice versa. */
    if(DATAH & 0x1)
    {
        DATAH &= ~0x1;
    }
    else
    {
        DATAH |= 0x1;
    }
}
/*-----------------------------------------------------------*/

/*
 * See the documentation at the top of this file.
 */
static void vWdtClearTask(void *pvParameters)
{
    /* Just to prevent compiler warnings. */
    (void) pvParameters;

    for(;;)
    {
        vTaskDelay(portTICK_TO_MS(500));

        if(CTK_RunCheck())
        {
            WDT_CTRL = 7;
        }

        prvToggleOnBoardLED();


    }
}
/*-----------------------------------------------------------*/
static void vDisplayTask(void *pvParameters)
{
    /* Just to prevent compiler warnings. */
    (void) pvParameters;

    vSemaphoreCreateBinary(xDisplaySemaphore);

    Display_PowerOnTest();
    Display_ContrastWrite(CHIP_RED, HIGH_CONTRAST_CMD);

    for(;;)
    {
        xSemaphoreTake(xDisplaySemaphore, portTICK_TO_MS(1000));

        portENTER_CRITICAL();
        Display_SendData();
        portEXIT_CRITICAL();

        vTaskDelay(portTICK_TO_MS(30));

        portENTER_CRITICAL();
        Display_SendCmd();
        portEXIT_CRITICAL();

        vTaskDelay(portTICK_TO_MS(10));
    }
}
/*-----------------------------------------------------------*/
static void vProcces(void *pvParameters)
{
    extern uint32_t keys_flag_l, keys_flag_h;

    TouchKey_t key_memory = KEY_UNDEFINE;
    /* Just to prevent compiler warnings. */
    (void) pvParameters;

    CTK_Init();

    for(;;)
    {
        CTK_Procces();

        key_press = Get_Key_Table((uint64_t)((uint64_t)keys_flag_h << 32) | keys_flag_l);

        if(key_memory != key_press)
        {
            key_memory = key_press;
            xSemaphoreGive(xKeySemaphore);
        }
    }
}
/*-----------------------------------------------------------*/
static void vKeyRunner(void *pvParameters)
{
    uint8_t slider_value = 0;

    /* Just to prevent compiler warnings. */
    (void) pvParameters;

    vSemaphoreCreateBinary(xKeySemaphore);

    Display_IconWrite(WHITE_POWER, true);
    Display_IconWrite(WHITE_PAUSE, true);
    Display_IconWrite(WHITE_LOCK, true);
    Display_IconWrite(WHITE_TIMER_ZONE, true);
    Display_IconWrite(WHITE_WARM_MIN, true);
    Display_IconWrite(WHITE_WARM_MID, true);
    Display_IconWrite(WHITE_WARM_MAX, true);
    Display_IconWrite(WHITE_TIMER_INC, true);
    Display_IconWrite(WHITE_TIMER_MINDER, true);
    Display_IconWrite(WHITE_TIMER_DEC, true);

    for(;;)
    {
        if(xSemaphoreTake(xKeySemaphore, portMAX_DELAY) == pdPASS)
        {
            if((key_press >= KEY_SLIDER_0) && (key_press <= KEY_SLIDER_P))
            {
                slider_value = key_press - KEY_SLIDER_0;

                Display_BarWrite(CHIP_WHITE, 10, true);
                Display_BarWrite(CHIP_RED, 10, false);
                Display_SliderWrite(CHIP_WHITE, 10, true);
                Display_SliderWrite(CHIP_WHITE, slider_value, false);
                Display_SliderWrite(CHIP_RED, slider_value, true);
                switch(slider_value)
                {
                    case 0:
                        Display_IconWrite(RED_BAR_0, true);
                        Display_IconWrite(WHITE_BAR_0, false);
                        break;
                    case 1:
                        Display_IconWrite(RED_BAR_1, true);
                        Display_IconWrite(WHITE_BAR_1, false);
                        break;
                    case 2:
                        Display_IconWrite(RED_BAR_2, true);
                        Display_IconWrite(WHITE_BAR_2, false);
                        break;
                    case 3:
                        Display_IconWrite(RED_BAR_3, true);
                        Display_IconWrite(WHITE_BAR_3, false);
                        break;
                    case 4:
                        Display_IconWrite(RED_BAR_4, true);
                        Display_IconWrite(WHITE_BAR_4, false);
                        break;
                    case 5:
                        Display_IconWrite(RED_BAR_5, true);
                        Display_IconWrite(WHITE_BAR_5, false);
                        break;
                    case 6:
                        Display_IconWrite(RED_BAR_6, true);
                        Display_IconWrite(WHITE_BAR_6, false);
                        break;
                    case 7:
                        Display_IconWrite(RED_BAR_7, true);
                        Display_IconWrite(WHITE_BAR_7, false);
                        break;
                    case 8:
                        Display_IconWrite(RED_BAR_8, true);
                        Display_IconWrite(WHITE_BAR_8, false);
                        break;
                    case 9:
                        Display_IconWrite(RED_BAR_9, true);
                        Display_IconWrite(WHITE_BAR_9, false);
                        break;
                    case 10:
                        Display_IconWrite(RED_BAR_P, true);
                        Display_IconWrite(WHITE_BAR_P, false);
                        break;
                    default:
                        break;
                }
            }
            else if(key_press == KEY_POWER)
            {
                Display_IconToggle(WHITE_POWER);
                Display_IconToggle(RED_POWER);
            }
            else if(key_press == KEY_PAUSE)
            {
                Display_IconToggle(RED_PAUSE);
                Display_IconToggle(WHITE_PAUSE);
            }
            else if(key_press == KEY_LOCK)
            {
                Display_IconToggle(RED_LOCK);
                Display_IconToggle(WHITE_LOCK);
            }
            else if(key_press == KEY_TIMER_ZONE)
            {
                Display_IconToggle(RED_TIMER_ZONE);
                Display_IconToggle(WHITE_TIMER_ZONE);
            }
            else if(key_press == KEY_WARM_MIN)
            {
                Display_IconToggle(RED_WARM_MIN);
                Display_IconToggle(WHITE_WARM_MIN);
            }
            else if(key_press == KEY_WARM_MID)
            {
                Display_IconToggle(RED_WARM_MID);
                Display_IconToggle(WHITE_WARM_MID);
            }
            else if(key_press == KEY_WARM_MAX)
            {
                Display_IconToggle(RED_WARM_MAX);
                Display_IconToggle(WHITE_WARM_MAX);
            }       
            else if(key_press == KEY_TIMER_INC)
            {
                Display_IconToggle(RED_TIMER_INC);
                Display_IconToggle(WHITE_TIMER_INC);
            }   
            else if(key_press == KEY_TIMER_MINDER)
            {
                Display_IconToggle(RED_TIMER_MINDER);
                Display_IconToggle(WHITE_TIMER_MINDER);
            }   
            else if(key_press == KEY_TIMER_DEC)
            {
                Display_IconToggle(RED_TIMER_DEC);
                Display_IconToggle(WHITE_TIMER_DEC);
            }                                                                 
            xSemaphoreGive(xDisplaySemaphore);
        }
    }
}
/*-----------------------------------------------------------*/