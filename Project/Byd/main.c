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
#include "i2c_int_master.h"
#include "i2c_slave.h"
#include "crc16.h"
#include "client_link.h"

static SemaphoreHandle_t xKeySemaphore;

static SemaphoreHandle_t xDisplaySemaphore;

static SemaphoreHandle_t xBuzzerSemaphore;

SemaphoreHandle_t xSlaveReceivedSemaphore;
SemaphoreHandle_t xSlaveTransmidSemaphore;

extern QueueHandle_t xSlaveReceivedQueue;
extern QueueHandle_t xSlaveTransmidQueue;

extern volatile uint8_t I2CSlaveTransmidBufferIndex;

static TouchKey_t key_press = KEY_UNDEFINE;
static TouchKey_t key_command = KEY_UNDEFINE;

static uint8_t key_long_press_count;

static uint8_t slider_ignore_cnt = 0;
static uint8_t touch_send_cnt = 0;

uint8_t slave_addres = 0xFF;

typedef struct
{
    uint8_t freq;
    uint8_t on_time;
    uint8_t off_time;
} BuzzerTone_t;

Read_Frame_t read_frame;
Write_Frame_t write_frame;

Slider_t slider_cmd;
bool direction_state = false;

const BuzzerTone_t power_up_tone[] =
{
    [0].freq = 20,
    [0].on_time = 50,
    [0].off_time = 50,
    [1].freq = 15,
    [1].on_time = 50,
    [1].off_time = 50,
    [2].freq = 12,
    [2].on_time = 100,
    [2].off_time = 100,
    [3].freq = 0
};
const BuzzerTone_t power_down_tone[] =
{
    [0].freq = 12,
    [0].on_time = 50,
    [0].off_time = 50,
    [1].freq = 15,
    [1].on_time = 50,
    [1].off_time = 50,
    [2].freq = 20,
    [2].on_time = 100,
    [2].off_time = 100,
    [3].freq = 0,
};

const BuzzerTone_t restart_tone[] =
{
    [0].freq = 15,
    [0].on_time = 100,
    [0].off_time = 100,
    [1].freq = 15,
    [1].on_time = 100,
    [1].off_time = 100,
    [2].freq = 15,
    [2].on_time = 100,
    [2].off_time = 100,
    [3].freq = 0,
};

const BuzzerTone_t lock_tone[] =
{
    [0].freq = 35,
    [0].on_time = 30,
    [0].off_time = 50,
    [1].freq = 35,
    [1].on_time = 30,
    [1].off_time = 50,
    [2].freq = 25,
    [2].on_time = 300,
    [2].off_time = 100,
    [3].freq = 0,
};

const BuzzerTone_t pause_tone[] =
{
    [0].freq = 15,
    [0].on_time = 40,
    [0].off_time = 80,
    [1].freq = 15,
    [1].on_time = 40,
    [1].off_time = 80,
    [2].freq = 0,
};

const BuzzerTone_t beep_tone[] =
{
    [0].freq = 15,
    [0].on_time = 50,
    [0].off_time = 0,
    [1].freq = 0
};

const BuzzerTone_t fail_tone[] =
{
    [0].freq = 10,
    [0].on_time = 255,
    [0].off_time = 0,
    [1].freq = 10,
    [1].on_time = 255,
    [1].off_time = 0,
    [2].freq = 10,
    [2].on_time = 255,
    [2].off_time = 0,
    [3].freq = 0
};

typedef struct
{
    const BuzzerTone_t *ptr;
} Struct_ToneTable_t;

typedef enum
{
    TONE_POWER_UP = 0,
    TONE_POWER_DOWN,
    TONE_RESTART,
    TONE_LOCK,
    TONE_PAUSE,
    TONE_BEEP,
    TONE_FAILURE,
    TONE_SUCCESS
} Tone_t;

static Tone_t sel_tone;


#define BUZZER_ACTIVE(ton)              \
{                                       \
    sel_tone = ton;                     \
    xSemaphoreGive(xBuzzerSemaphore);   \
}                                       \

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
static void vBuzzer(void *pvParameters);
static void vI2CMaster(void *pvParameters);
static void vI2CSlaveRx(void *pvParameters);
static void vI2CSlaveTx(void *pvParameters);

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

#ifdef MASTER_BOARD_ACTIVE
    xTaskCreate(vBuzzer, "Buzzer", configMINIMAL_STACK_SIZE, NULL, tskIDLE_PRIORITY, (TaskHandle_t *) NULL);
    xTaskCreate(vI2CMaster, "I2CMaster", configMINIMAL_STACK_SIZE, NULL, tskIDLE_PRIORITY + 2, (TaskHandle_t *) NULL);
#else
    vSemaphoreCreateBinary(xSlaveReceivedSemaphore);
    vSemaphoreCreateBinary(xSlaveTransmidSemaphore);
    xI2CSlaveInitMinimal(7, 4);

    xTaskCreate(vI2CSlaveRx, "I2CSlaveRx", configMINIMAL_STACK_SIZE, NULL, tskIDLE_PRIORITY + 2, (TaskHandle_t *) NULL);
    xTaskCreate(vI2CSlaveTx, "I2CSlaveTx", configMINIMAL_STACK_SIZE, NULL, tskIDLE_PRIORITY + 2, (TaskHandle_t *) NULL);
#endif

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
    TRISC = 0xF6;
    TRISE = 0;
    PE1 = PE2 = 1;
    TRISH &= ~0x1;
    DATAH &= ~0x1;
    TRISA &= ~0x1;
    TRISB = 0x0C;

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

        PA0 = 1;

        if(CTK_RunCheck())
        {
            WDT_CTRL = 7;
            PA0 = 0;
        }

        prvToggleOnBoardLED();

        key_long_press_count++;
    }
}
/*-----------------------------------------------------------*/
static void vDisplayTask(void *pvParameters)
{
    /* Just to prevent compiler warnings. */
    (void) pvParameters;

    vSemaphoreCreateBinary(xDisplaySemaphore);

    Display_PowerOnTest();
    Display_ContrastWrite(CHIP_RED, CONTRAST_CMD_RED);
    Display_ContrastWrite(CHIP_WHITE, CONTRAST_CMD_WHITE);

    for(;;)
    {
        xSemaphoreTake(xDisplaySemaphore, portTICK_TO_MS(300));

        Display_SendData();

        vTaskDelay(portTICK_TO_MS(20));

        Display_SendCmd();

        vTaskDelay(portTICK_TO_MS(20));
    }
}
/*-----------------------------------------------------------*/
static void vProcces(void *pvParameters)
{
    extern uint32_t keys_flag_l, keys_flag_h;

    uint8_t temp_count = 0;

    TouchKey_t key_memory = KEY_UNDEFINE;
    /* Just to prevent compiler warnings. */
    (void) pvParameters;

    CTK_Init();

    key_long_press_count = 0;

    for(;;)
    {
        portYIELD();

        CTK_Procces();

        key_press = Get_Key_Table((uint64_t)((uint64_t)keys_flag_h << 32) | keys_flag_l);

        if(touch_send_cnt == 0)
        {
            if(read_frame.touch != key_press)
            {
                read_frame.touch = key_press;
                touch_send_cnt = TOUCH_SEND_COUNT;
            }
        }

        if(key_press == KEY_RELEASE)
        {
            key_long_press_count = 0;
        }
        else if(key_long_press_count >= KEY_LONG_PRESS_COUNT_LIMIT)
        {
            switch(key_press)
            {
                case KEY_POWER:
                    key_press = KEY_POWER_LONG;
                    break;
                case KEY_LOCK:
                    key_press = KEY_LOCK_LONG;
                    break;
                case KEY_TIMER_INC:
                    key_press = KEY_TIMER_INC_LONG;
                    if(temp_count != key_long_press_count)
                    {
                        key_memory = KEY_RELEASE;
                    }
                    break;
                case KEY_TIMER_DEC:
                    key_press = KEY_TIMER_DEC_LONG;
                    if(temp_count != key_long_press_count)
                    {
                        key_memory = KEY_RELEASE;
                    }
                    break;
                default:
                    break;
            }
        }
        if(key_memory != key_press)
        {
            temp_count = key_long_press_count;
            key_memory = key_press;
            xSemaphoreGive(xKeySemaphore);
        }
    }
}
/*-----------------------------------------------------------*/
static void vKeyRunner(void *pvParameters)
{
    uint8_t slider_value = 0;
    uint8_t display_value = 0;
    bool power_state = false;

    /* Just to prevent compiler warnings. */
    (void) pvParameters;

    vSemaphoreCreateBinary(xKeySemaphore);
    xSemaphoreGive(xKeySemaphore);

#ifdef MASTER_BOARD_ACTIVE
    //PE1 = PE2 = 1;
    Display_IconWrite(WHITE_POWER, true);
#else
    // Display_IconWrite(WHITE_TIMER_ZONE, true);
    // Display_IconWrite(WHITE_WARM_MIN, true);
    // Display_IconWrite(WHITE_WARM_MID, true);
    // Display_IconWrite(WHITE_WARM_MAX, true);
    // Display_BarWrite(CHIP_WHITE, 10, true);
    // Display_SliderWrite(CHIP_WHITE, 10, true);
#endif
    for(;;)
    {
        if(xSemaphoreTake(xKeySemaphore, portMAX_DELAY) == pdPASS)
        {
            if(key_command != KEY_UNDEFINE)
            {
                key_press = key_command;
                key_command = KEY_UNDEFINE;
            }
#ifdef MASTER_BOARD_ACTIVE
            if(key_press == KEY_POWER_LONG)
            {
                if(power_state == false)
                {
                    power_state = true;
                    //PE1 = PE2 = 1;
                    Display_IconWrite(WHITE_POWER, false);
                    Display_IconWrite(WHITE_PAUSE, true);
                    Display_IconWrite(WHITE_LOCK, true);
                    Display_IconWrite(WHITE_TIMER_ZONE, true);
                    Display_IconWrite(WHITE_WARM_MIN, true);
                    Display_IconWrite(WHITE_WARM_MID, true);
                    Display_IconWrite(WHITE_WARM_MAX, true);
                    Display_IconWrite(WHITE_TIMER_INC, true);
                    Display_IconWrite(WHITE_TIMER_MINDER, true);
                    Display_IconWrite(WHITE_TIMER_DEC, true);
                    Display_BarWrite(CHIP_WHITE, 10, true);
                    Display_SliderWrite(CHIP_WHITE, 10, true);

                    Display_IconWrite(RED_POWER, true);
                    Display_IconWrite(RED_PAUSE, false);
                    Display_IconWrite(RED_LOCK, false);
                    Display_IconWrite(RED_TIMER_ZONE, false);
                    Display_IconWrite(RED_WARM_MIN, false);
                    Display_IconWrite(RED_WARM_MID, false);
                    Display_IconWrite(RED_WARM_MAX, false);
                    Display_IconWrite(RED_TIMER_INC, false);
                    Display_IconWrite(RED_TIMER_MINDER, false);
                    Display_IconWrite(RED_TIMER_DEC, false);
                    Display_BarWrite(CHIP_RED, 10, false);
                    Display_SliderWrite(CHIP_RED, 10, false);
                    BUZZER_ACTIVE(TONE_POWER_UP);
                }
            }
            else if(key_press == KEY_POWER)
            {
                if(power_state == true)
                {
                    power_state = false;
                    //PE1 = PE2 = 0;
                    Display_IconWrite(WHITE_POWER, true);
                    Display_IconWrite(WHITE_PAUSE, false);
                    Display_IconWrite(WHITE_LOCK, false);
                    Display_IconWrite(WHITE_TIMER_ZONE, false);
                    Display_IconWrite(WHITE_WARM_MIN, false);
                    Display_IconWrite(WHITE_WARM_MID, false);
                    Display_IconWrite(WHITE_WARM_MAX, false);
                    Display_IconWrite(WHITE_TIMER_INC, false);
                    Display_IconWrite(WHITE_TIMER_MINDER, false);
                    Display_IconWrite(WHITE_TIMER_DEC, false);
                    Display_BarWrite(CHIP_WHITE, 10, false);
                    Display_SliderWrite(CHIP_WHITE, 10, false);
                    Display_IconWrite(WHITE_NO_PAN, false);
                    Display_IconWrite(WHITE_HEAT, false);

                    Display_IconWrite(RED_POWER, false);
                    Display_IconWrite(RED_PAUSE, false);
                    Display_IconWrite(RED_LOCK, false);
                    Display_IconWrite(RED_TIMER_ZONE, false);
                    Display_IconWrite(RED_WARM_MIN, false);
                    Display_IconWrite(RED_WARM_MID, false);
                    Display_IconWrite(RED_WARM_MAX, false);
                    Display_IconWrite(RED_TIMER_INC, false);
                    Display_IconWrite(RED_TIMER_MINDER, false);
                    Display_IconWrite(RED_TIMER_DEC, false);
                    Display_BarWrite(CHIP_RED, 10, false);
                    Display_SliderWrite(CHIP_RED, 10, false);
                    Display_CharacterWrite(DISP_LOW, _NULL);
                    Display_CharacterWrite(DISP_HIGH, _NULL);
                    display_value = 0;
                    BUZZER_ACTIVE(TONE_POWER_DOWN);
                }
            }
            if(power_state)
#endif
            {
                if(slider_cmd.bits.mode == SLIDER_OFF)
                {
                    Display_BarWrite(CHIP_WHITE, 10, false);
                    Display_BarWrite(CHIP_RED, 10, false);
                    Display_SliderWrite(CHIP_WHITE, 10, false);
                    Display_SliderWrite(CHIP_RED, 10, false);
                }
                else if(slider_cmd.bits.mode == SLIDER_WARNING)
                {
                    Display_BarWrite(CHIP_WHITE, 10, false);
                    Display_BarWrite(CHIP_RED, 10, false);
                    Display_SliderWrite(CHIP_WHITE, 10, false);
                    Display_SliderWrite(CHIP_RED, 10, false);
                    switch(slider_cmd.bits.slider)
                    {
                        case 0:
                            Display_IconWrite(RED_BAR_0, true);
                            break;
                        case 1:
                            Display_IconWrite(RED_BAR_1, true);
                            break;
                        case 2:
                            Display_IconWrite(RED_BAR_2, true);
                            break;
                        case 3:
                            Display_IconWrite(RED_BAR_3, true);
                            break;
                        case 4:
                            Display_IconWrite(RED_BAR_4, true);
                            break;
                        case 5:
                            Display_IconWrite(RED_BAR_5, true);
                            break;
                        case 6:
                            Display_IconWrite(RED_BAR_6, true);
                            break;
                        case 7:
                            Display_IconWrite(RED_BAR_7, true);
                            break;
                        case 8:
                            Display_IconWrite(RED_BAR_8, true);
                            break;
                        case 9:
                            Display_IconWrite(RED_BAR_9, true);
                            break;
                        case 10:
                            Display_IconWrite(RED_BAR_P, true);
                            break;
                        default:
                            break;
                    }
                }
                else if((key_press >= KEY_SLIDER_0) && (key_press <= KEY_SLIDER_P))
                {
                    if(slider_cmd.bits.mode == SLIDER_DOUBLE_COLOR)
                    {
                        slider_ignore_cnt = SLIDER_IGNORE_COUNT;
                        slider_value = key_press - KEY_SLIDER_0;
                        read_frame.slider.bits.slider = slider_value;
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
                    else if(slider_cmd.bits.mode == SLIDER_SINGLE_COLOR_RED)
                    {
                        slider_ignore_cnt = SLIDER_IGNORE_COUNT;
                        slider_value = key_press - KEY_SLIDER_0;
                        read_frame.slider.bits.slider = slider_value;
                        Display_BarWrite(CHIP_WHITE, 10, false);
                        Display_BarWrite(CHIP_RED, 10, false);
                        Display_SliderWrite(CHIP_WHITE, 10, true);
                        Display_SliderWrite(CHIP_RED, 10, true);
                        switch(slider_value)
                        {
                            case 0:
                                Display_IconWrite(RED_BAR_0, true);
                                Display_IconWrite(WHITE_BAR_0, true);
                                break;
                            case 1:
                                Display_IconWrite(RED_BAR_1, true);
                                Display_IconWrite(WHITE_BAR_1, true);
                                break;
                            case 2:
                                Display_IconWrite(RED_BAR_2, true);
                                Display_IconWrite(WHITE_BAR_2, true);
                                break;
                            case 3:
                                Display_IconWrite(RED_BAR_3, true);
                                Display_IconWrite(WHITE_BAR_3, true);
                                break;
                            case 4:
                                Display_IconWrite(RED_BAR_4, true);
                                Display_IconWrite(WHITE_BAR_4, true);
                                break;
                            case 5:
                                Display_IconWrite(RED_BAR_5, true);
                                Display_IconWrite(WHITE_BAR_5, true);
                                break;
                            case 6:
                                Display_IconWrite(RED_BAR_6, true);
                                Display_IconWrite(WHITE_BAR_6, true);
                                break;
                            case 7:
                                Display_IconWrite(RED_BAR_7, true);
                                Display_IconWrite(WHITE_BAR_7, true);
                                break;
                            case 8:
                                Display_IconWrite(RED_BAR_8, true);
                                Display_IconWrite(WHITE_BAR_8, true);
                                break;
                            case 9:
                                Display_IconWrite(RED_BAR_9, true);
                                Display_IconWrite(WHITE_BAR_9, true);
                                break;
                            case 10:
                                Display_IconWrite(RED_BAR_P, true);
                                Display_IconWrite(WHITE_BAR_P, true);
                                break;
                            default:
                                break;
                        }
                    }
                }
                // else if(key_press == KEY_PAUSE)
                // {
                //     Display_IconToggle(RED_PAUSE);
                //     Display_IconToggle(WHITE_PAUSE);
                //     BUZZER_ACTIVE(TONE_PAUSE);
                // }
                // else if(key_press == KEY_LOCK_LONG)
                // {
                //     Display_IconToggle(RED_LOCK);
                //     Display_IconToggle(WHITE_LOCK);
                //     BUZZER_ACTIVE(TONE_LOCK);
                // }
                // else if(key_press == KEY_TIMER_ZONE)
                // {
                //     Display_IconToggle(RED_TIMER_ZONE);
                //     Display_IconToggle(WHITE_TIMER_ZONE);
                //     Display_IconToggle(WHITE_NO_PAN);
                //     Display_IconToggle(WHITE_HEAT);
                // }
                // else if(key_press == KEY_WARM_MIN)
                // {
                //     Display_IconToggle(RED_WARM_MIN);
                //     Display_IconToggle(WHITE_WARM_MIN);
                // }
                // else if(key_press == KEY_WARM_MID)
                // {
                //     Display_IconToggle(RED_WARM_MID);
                //     Display_IconToggle(WHITE_WARM_MID);
                // }
                // else if(key_press == KEY_WARM_MAX)
                // {
                //     Display_IconToggle(RED_WARM_MAX);
                //     Display_IconToggle(WHITE_WARM_MAX);
                // }
                // else if(key_press == KEY_TIMER_INC)
                // {
                //     if(display_value < 99)
                //     {
                //         display_value++;
                //     }
                //     Display_CharacterWrite(DISP_LOW, display_value % 10);
                //     Display_CharacterWrite(DISP_HIGH, (display_value / 10) % 10);
                //     Display_IconToggle(RED_TIMER_INC);
                //     Display_IconToggle(WHITE_TIMER_INC);
                //     BUZZER_ACTIVE(TONE_BEEP);
                // }
                // else if(key_press == KEY_TIMER_INC_LONG)
                // {
                //     if(display_value <= 89)
                //     {
                //         display_value += 10;
                //     }
                //     else
                //     {
                //         display_value = 99;
                //     }
                //     Display_CharacterWrite(DISP_LOW, display_value % 10);
                //     Display_CharacterWrite(DISP_HIGH, (display_value / 10) % 10);
                //     Display_IconToggle(RED_TIMER_INC);
                //     Display_IconToggle(WHITE_TIMER_INC);
                //     BUZZER_ACTIVE(TONE_BEEP);
                // }
                // else if(key_press == KEY_TIMER_MINDER)
                // {
                //     display_value = 10;
                //     Display_CharacterWrite(DISP_LOW, display_value % 10);
                //     Display_CharacterWrite(DISP_HIGH, (display_value / 10) % 10);
                //     Display_IconToggle(RED_TIMER_MINDER);
                //     Display_IconToggle(WHITE_TIMER_MINDER);
                //     BUZZER_ACTIVE(TONE_BEEP);
                // }
                // else if(key_press == KEY_TIMER_DEC)
                // {
                //     if(display_value)
                //     {
                //         display_value--;
                //     }
                //     Display_CharacterWrite(DISP_LOW, display_value % 10);
                //     Display_CharacterWrite(DISP_HIGH, (display_value / 10) % 10);
                //     Display_IconToggle(RED_TIMER_DEC);
                //     Display_IconToggle(WHITE_TIMER_DEC);
                //     BUZZER_ACTIVE(TONE_BEEP);
                // }
                // else if(key_press == KEY_TIMER_DEC_LONG)
                // {
                //     if(display_value >= 10)
                //     {
                //         display_value -= 10;
                //     }
                //     else
                //     {
                //         display_value = 0;
                //     }
                //     Display_CharacterWrite(DISP_LOW, display_value % 10);
                //     Display_CharacterWrite(DISP_HIGH, (display_value / 10) % 10);
                //     Display_IconToggle(RED_TIMER_DEC);
                //     Display_IconToggle(WHITE_TIMER_DEC);
                //     BUZZER_ACTIVE(TONE_BEEP);
                // }
            }
            xSemaphoreGive(xDisplaySemaphore);
        }
    }
}
/*-----------------------------------------------------------*/

static void vBuzzer(void *pvParameters)
{
    uint8_t step;

    Struct_ToneTable_t tone_struct[] =
    {
        [0].ptr = power_up_tone,
        [1].ptr = power_down_tone,
        [2].ptr = restart_tone,
        [3].ptr = lock_tone,
        [4].ptr = pause_tone,
        [5].ptr = beep_tone,
        [6].ptr = fail_tone
    };

    /* Just to prevent compiler warnings. */
    (void) pvParameters;

    vSemaphoreCreateBinary(xBuzzerSemaphore);

    BUZZER_ACTIVE(TONE_RESTART);

    for(;;)
    {
        if(xSemaphoreTake(xBuzzerSemaphore, portMAX_DELAY) == pdPASS)
        {
            step = 0;
            while(tone_struct[sel_tone].ptr[step].freq)
            {
                BEEP_ON(tone_struct[sel_tone].ptr[step].freq);
                vTaskDelay(portTICK_TO_MS(tone_struct[sel_tone].ptr[step].on_time));
                BEEP_OFF();
                vTaskDelay(portTICK_TO_MS(tone_struct[sel_tone].ptr[step].off_time));
                step++;
            }
        }
    }
}

/*-----------------------------------------------------------*/
uint8_t buffer[7];
/*-----------------------------------------------------------*/
void Sent_Set_Adr(uint8_t adr)
{
    buffer[0] = FRAME_ADR_SET;
    buffer[1] = adr;
    buffer[2] = 0x0;
    buffer[3] = 0x0;
    buffer[4] = 0x0;
    uint16_t crc = CaclCRC16(buffer, 5);
    buffer[5] = crc & 0xFF;
    buffer[6] = crc >> 8;
    vI2CMasterWriteData(0xFF, buffer, 7);
    vTaskDelay(portTICK_TO_MS(30));
}
/*-----------------------------------------------------------*/
void Sent_Next_Link(uint8_t adr)
{
    buffer[0] = FRAME_NEXT_LINK;
    buffer[1] = 0x0;
    buffer[2] = 0x0;
    buffer[3] = 0x0;
    buffer[4] = 0x0;
    uint16_t crc = CaclCRC16(buffer, 5);
    buffer[5] = crc & 0xFF;
    buffer[6] = crc >> 8;
    vI2CMasterWriteData(adr << 1, buffer, 7);
    vTaskDelay(portTICK_TO_MS(30));
}
/*-----------------------------------------------------------*/
void Sent_Leds_Frame(uint8_t adr)
{
    buffer[0] = FRAME_WRITE_LEDS;
    buffer[1] = 0x10 + adr;
    buffer[2] = 0xFF;
    buffer[3] = 0xFF;
    buffer[4] = 0x3;
    uint16_t crc = CaclCRC16(buffer, 5);
    buffer[5] = crc & 0xFF;
    buffer[6] = crc >> 8;
    vI2CMasterWriteData(adr << 1, buffer, 7);
    vTaskDelay(portTICK_TO_MS(30));
}
/*-----------------------------------------------------------*/
bool Sent_Read_Adr(uint8_t adr)
{
    buffer[2] = buffer[3] = 0;
    vI2CMasterReadData(adr << 1, buffer, 4);
    vTaskDelay(portTICK_TO_MS(30));
    uint16_t crc = CaclCRC16(buffer, 2);
    if((buffer[2] == (crc & 0xFF)) && (buffer[3] == (crc >> 8)))
    {
        return true;
    }
    return false;
}
/*-----------------------------------------------------------*/
#ifdef MASTER_BOARD_ACTIVE
static void vI2CMaster(void *pvParameters)
{
    uint8_t slave_adr = 1;
    bool r_ok = false;
    bool l_ok = false;
    uint8_t try_cnt = 0;
    FrameError_t error = NO_FRAME_ERR;
    uint8_t number_of_r_zone = NUMBER_OF_R_ZONE;
    uint8_t number_of_l_zone = NUMBER_OF_L_ZONE;
    uint8_t lost_frame_cnt = 0;
    uint8_t lost_frame_adr = 0;

    /* Just to prevent compiler warnings. */
    (void) pvParameters;

    xI2CMasterInitMinimal();

    Link_Init();

    while(1)
    {
        vTaskDelay(portTICK_TO_MS(10));
    }

    CLR_SCL();
    CLR_SDA();
    vTaskDelay(portTICK_TO_MS(250));
    SET_SDA();
    SET_SCL();
    vTaskDelay(portTICK_TO_MS(25));

    while(error == NO_FRAME_ERR)
    {
        if(number_of_r_zone || number_of_l_zone)
        {
            Sent_Set_Adr(slave_adr);

            if(number_of_l_zone)
            {
                if(Sent_Read_Adr(slave_adr))
                {
                    number_of_l_zone--;
                    l_ok = true;
                    if(number_of_l_zone)
                    {
                        Sent_Next_Link(slave_adr);
                    }
                }
                else if(slave_adr > 1)
                {
                    Sent_Next_Link(slave_adr - 1);
                }
            }
            else
            {
                l_ok = true;
            }
            if(number_of_r_zone)
            {
                if(Sent_Read_Adr(slave_adr + R_ZONE_OFFSET))
                {
                    number_of_r_zone--;
                    r_ok = true;
                    if(number_of_r_zone)
                    {
                        Sent_Next_Link(slave_adr + R_ZONE_OFFSET);
                    }
                }
                else if(slave_adr > 1)
                {
                    Sent_Next_Link(slave_adr + (R_ZONE_OFFSET - 1));
                }
            }
            else
            {
                r_ok = true;
            }
            if(r_ok && l_ok)
            {
                try_cnt = 0;
                slave_adr++;
                r_ok = l_ok = false;
            }
            else if(++try_cnt > FRAME_TRY_COUNT)
            {
                error = LOST_CONNECT_ERR;
            }
        }
        else
        {
            break;
        }
    }
    if(error)
    {
        //vTaskDelay(portTICK_TO_MS(1000));
        SOFT_RST = 0x55;//FAIL RESTART
        while(1);
    }
    while(1)
    {
        if(number_of_l_zone)
        {
            slave_adr = number_of_l_zone;
            number_of_l_zone--;
            if(Sent_Read_Adr(slave_adr))
            {
                if(lost_frame_adr == slave_adr)
                {
                    lost_frame_cnt = 0;
                    lost_frame_adr = 0;
                }
                Sent_Leds_Frame(slave_adr);
            }
            else
            {
                if(lost_frame_adr == 0)
                {
                    lost_frame_adr = slave_adr;
                }
                else
                {
                    if(lost_frame_adr == slave_adr)
                    {
                        lost_frame_cnt++;
                    }
                }
            }
        }
        else if(number_of_r_zone)
        {
            slave_adr = number_of_r_zone + R_ZONE_OFFSET;
            number_of_r_zone--;
            if(Sent_Read_Adr(slave_adr))
            {
                if(lost_frame_adr == slave_adr)
                {
                    lost_frame_cnt = 0;
                    lost_frame_adr = 0;
                }
                Sent_Leds_Frame(slave_adr);
            }
            else
            {
                if(lost_frame_adr == 0)
                {
                    lost_frame_adr = slave_adr;
                }
                else
                {
                    if(lost_frame_adr == slave_adr)
                    {
                        lost_frame_cnt++;
                    }
                }
            }
        }
        else
        {
            number_of_r_zone = NUMBER_OF_R_ZONE;
            number_of_l_zone = NUMBER_OF_L_ZONE;
        }
        if(lost_frame_cnt > LOST_FRAME_TRY_COUNT)
        {
            SOFT_RST = 0x55;//FAIL RESTART
            while(1);
        }
    }
}
#else
/*-----------------------------------------------------------*/
// void send_debug(uint8_t dta)
// {
//     TRISB &= (~0x08);
//     PB3 = 1;
//     PE0 = 0;
//     for(volatile uint8_t t = 0 ; t < 10; t++);
//     for(uint8_t i = 0 ; i < 8; i++)
//     {
//         if(dta & 0x80)
//         {
//             PB3 = 1;
//         }
//         else
//         {
//             PB3 = 0;
//         }
//         dta <<= 1;
//         PE0 = 1;
//         for(volatile uint8_t t = 0 ; t < 10; t++);
//         PE0 = 0;
//         for(volatile uint8_t t = 0 ; t < 10; t++);
//     }
// }
/*-----------------------------------------------------------*/

void vApplicationTickHook(void)
{
    static uint8_t rst_count = 0;
    if(!PC4 && !PC5) // SDA ve SCL pin
    {
        if(++rst_count > 15) // 150mSn
        {
            PA0 = 1;
            for(volatile int i = 0; i < 100; i++);
            PA0 = 0;
            for(volatile int i = 0; i < 100; i++);
            PA0 = 1;
            for(volatile int i = 0; i < 100; i++);
            PA0 = 0;
            for(volatile int i = 0; i < 100; i++);
            PA0 = 1;
            for(volatile int i = 0; i < 100; i++);
            PA0 = 0;
            for(volatile int i = 0; i < 100; i++);
            PA0 = 1;
            for(volatile int i = 0; i < 100; i++);
            PA0 = 0;
            SOFT_RST = 0x55;    //LOST MSG RESTART
            while(1);
        }
    }
    else
    {
        rst_count = 0;
    }
}

/*-----------------------------------------------------------*/

static void vI2CSlaveRx(void *pvParameters)
{
    uint8_t mem_led1 = 0xAA;
    uint8_t mem_led2 = 0xAA;
    uint8_t mem_led3 = 0xAA;
    uint8_t mem_mode = 0xAA;
    uint8_t i;
    /* Just to prevent compiler warnings. */
    (void) pvParameters;

    REG_ADDR = 0x18;
    REG_DATA |= 0x0C;// PB2 & PB3 Pull-Up On

    PB4 = 0; // Right
    PB5 = 0; // Left
    PB6 = 0;
    PB7 = 0;

    while(1)
    {
        if(!PB2)
        {
            vTaskDelay(portTICK_TO_MS(10));
            if(!PB2)
            {
                if(!PB2)
                {
                    PB4 = 1; // Left
                    PB5 = 0; // Right
                    while(!PB2)
                    {
                        vTaskDelay(portTICK_TO_MS(10));
                    }
                    PB4 = 0; // Left
                    PB5 = 0; // Right
                    PB6 = 1;
                    PB7 = 0;
                    break;
                }
            }
        }
        else if(!PB3)
        {
            vTaskDelay(portTICK_TO_MS(10));
            if(!PB3)
            {
                if(!PB3)
                {
                    PB4 = 0; // Left
                    PB5 = 1; // Right
                    while(!PB3)
                    {
                        vTaskDelay(portTICK_TO_MS(10));
                    }
                    PB4 = 0; // Left
                    PB5 = 0; // Right
                    PB6 = 0;
                    PB7 = 1;
                    direction_state = true;
                    break;
                }
            }
        }
        vTaskDelay(portTICK_TO_MS(10));
    }

    xQueueReset(xSlaveReceivedQueue);

    for(;;)
    {
        if(xSemaphoreTake(xSlaveReceivedSemaphore, portMAX_DELAY) == pdPASS)
        {
            uint8_t index = 0;
            while(xQueueReceive(xSlaveReceivedQueue, (uint8_t *)((uint8_t *)write_frame + index), 0) == (portBASE_TYPE) pdTRUE)
            {
                if(++index > 6)
                {
                    break;
                }
            }
            if(write_frame.crc == CaclCRC16((uint8_t *)write_frame, 5))
            {
                switch(write_frame.frame)
                {
                    case SET_ADR_FRAME:
                        if(direction_state)
                        {
                            vI2CSlaveAddrSet(write_frame.slider.value + R_ZONE_OFFSET);
                        }
                        else
                        {
                            vI2CSlaveAddrSet(write_frame.slider.value);
                        }
                        break;
                    case NEXT_LINK_FRAME:
                        if(direction_state)
                        {
                            PB4 = 0; // Left
                            PB5 = 1; // Right
                        }
                        else
                        {
                            PB4 = 1; // Left
                            PB5 = 0; // Right
                        }
                        break;
                    case WRITE_LED_FRAME:
                        slider_cmd.value = write_frame.slider.value;
                        if(mem_mode != slider_cmd.bits.mode)
                        {
                            mem_mode = slider_cmd.bits.mode;
                            key_command = read_frame.slider.bits.slider + KEY_SLIDER_0;
                            xSemaphoreGive(xKeySemaphore);
                        }
                        if(slider_ignore_cnt)
                        {
                            --slider_ignore_cnt;
                        }
                        else if(read_frame.slider.bits.slider != slider_cmd.bits.slider && slider_cmd.bits.slider != 0xF)
                        {
                            key_command = slider_cmd.bits.slider + KEY_SLIDER_0;
                            xSemaphoreGive(xKeySemaphore);
                        }
                        if(mem_led1 != write_frame.led1)
                        {
                            mem_led1 = write_frame.led1;
                            for(i = 0; i < 8; i++)
                            {
                                if(write_frame.led1 & 0x1)
                                {
                                    Display_IconWrite(RED_WARM_MIN + i, true);
                                }
                                else
                                {
                                    Display_IconWrite(RED_WARM_MIN + i, false);
                                }
                                write_frame.led1 >>= 1;
                            }
                        }
                        if(mem_led2 != write_frame.led2)
                        {
                            mem_led2 = write_frame.led2;
                            for(i = 0; i < 8; i++)
                            {
                                if(write_frame.led2 & 0x1)
                                {
                                    Display_IconWrite(WHITE_WARM_MIN + i, true);
                                }
                                else
                                {
                                    Display_IconWrite(WHITE_WARM_MIN + i, false);
                                }
                                write_frame.led2 >>= 1;
                            }
                        }
                        if(mem_led3 != write_frame.led3)
                        {
                            mem_led3 = write_frame.led3;
                            if(write_frame.led3 & 0x1)
                            {
                                Display_IconWrite(RED_FUTURE_FONC_2, true);
                            }
                            else
                            {
                                Display_IconWrite(RED_FUTURE_FONC_2, false);
                            }
                            if(write_frame.led3 & 0x2)
                            {
                                Display_IconWrite(WHITE_FUTURE_FONC_2, true);
                            }
                            else
                            {
                                Display_IconWrite(WHITE_FUTURE_FONC_2, false);
                            }
                        }
                        xSemaphoreGive(xDisplaySemaphore);
                        break;
                    default:
                        break;
                }
            }
            I2CSlaveTransmidBufferIndex = 0; 
            xQueueReset(xSlaveReceivedQueue);
            xSemaphoreGive(xSlaveTransmidSemaphore);// reload
        }
    }
}
/*-----------------------------------------------------------*/
static void vI2CSlaveTx(void *pvParameters)
{    
    uint8_t rst_cnt = 0;

    read_frame.slider.value = 0;
    read_frame.touch = 0;

    /* Just to prevent compiler warnings. */
    (void) pvParameters;

    xSemaphoreGive(xSlaveTransmidSemaphore);// reload

    for(;;)
    {
        if(xSemaphoreTake(xSlaveTransmidSemaphore, portTICK_TO_MS(2000)) == pdPASS)
        {
            rst_cnt = 0;
            xQueueReset(xSlaveTransmidQueue);
            xQueueSend(xSlaveTransmidQueue, &read_frame.slider.value, 0);
            xQueueSend(xSlaveTransmidQueue, &read_frame.touch, 0);
            read_frame.crc = CaclCRC16((uint8_t *)read_frame, 2);
            xQueueSend(xSlaveTransmidQueue, &read_frame.crc, 0);
            xQueueSend(xSlaveTransmidQueue, (uint8_t *)&read_frame.crc + 1, 0);  
            I2CSlaveTransmidBufferIndex = 0;          
            if(touch_send_cnt)
            {
                --touch_send_cnt;
            }
        }
        else if(vI2CSlaveAddrGet() != 0x7F)
        {
            PA0 = 1;
            for(volatile int i = 0; i < 100; i++);
            PA0 = 0;
            for(volatile int i = 0; i < 100; i++);
            PA0 = 1;
            for(volatile int i = 0; i < 100; i++);
            PA0 = 0;
            SOFT_RST = 0x55;    //LOST MSG RESTART
            while(1);
        }
    }
}
/*-----------------------------------------------------------*/
#endif
