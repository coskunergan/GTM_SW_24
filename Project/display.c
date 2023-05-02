/*
 *  Display Library
 *
 *  Created on: Apr 19, 2020
 *
 *  Author: Coskun ERGAN
 */

#include "FreeRTOS.h"
#include "display.h"

#define BIT_DELAY_TIME 21

const DisplayTableByte_t display_table[] =
{
    {.bits.chip = CHIP_DISPLAY, .bits.index = 1}, // DISPLAY_LOW
    {.bits.chip = CHIP_DISPLAY, .bits.index = 2}  // DISPLAY_HIGH
};

const DisplayIconTableByte_t icon_table[] =
{
    {.bits.chip = CHIP_RED, .bits.index = 1, .bits.bits = 0}, //  RED_SLIDER_0
    {.bits.chip = CHIP_RED, .bits.index = 1, .bits.bits = 1}, //  RED_SLIDER_1
    {.bits.chip = CHIP_RED, .bits.index = 1, .bits.bits = 2}, //  RED_SLIDER_2
    {.bits.chip = CHIP_RED, .bits.index = 1, .bits.bits = 3}, //  RED_SLIDER_3
    {.bits.chip = CHIP_RED, .bits.index = 1, .bits.bits = 4}, //  RED_SLIDER_4
    {.bits.chip = CHIP_RED, .bits.index = 1, .bits.bits = 5}, //  RED_SLIDER_5
    {.bits.chip = CHIP_RED, .bits.index = 1, .bits.bits = 6}, //  RED_SLIDER_6
    {.bits.chip = CHIP_RED, .bits.index = 2, .bits.bits = 0}, //  RED_SLIDER_7
    {.bits.chip = CHIP_RED, .bits.index = 2, .bits.bits = 1}, //  RED_SLIDER_8
    {.bits.chip = CHIP_RED, .bits.index = 2, .bits.bits = 2}, //  RED_SLIDER_9
    {.bits.chip = CHIP_RED, .bits.index = 2, .bits.bits = 3}, //  RED_SLIDER_P
    {.bits.chip = CHIP_RED, .bits.index = 3, .bits.bits = 0}, //  RED_BAR_0
    {.bits.chip = CHIP_RED, .bits.index = 3, .bits.bits = 1}, //  RED_BAR_1
    {.bits.chip = CHIP_RED, .bits.index = 3, .bits.bits = 2}, //  RED_BAR_2
    {.bits.chip = CHIP_RED, .bits.index = 3, .bits.bits = 3}, //  RED_BAR_3
    {.bits.chip = CHIP_RED, .bits.index = 3, .bits.bits = 4}, //  RED_BAR_4
    {.bits.chip = CHIP_RED, .bits.index = 3, .bits.bits = 5}, //  RED_BAR_5
    {.bits.chip = CHIP_RED, .bits.index = 3, .bits.bits = 6}, //  RED_BAR_6
    {.bits.chip = CHIP_RED, .bits.index = 4, .bits.bits = 0}, //  RED_BAR_7
    {.bits.chip = CHIP_RED, .bits.index = 4, .bits.bits = 1}, //  RED_BAR_8
    {.bits.chip = CHIP_RED, .bits.index = 4, .bits.bits = 2}, //  RED_BAR_9
    {.bits.chip = CHIP_RED, .bits.index = 4, .bits.bits = 3}, //  RED_BAR_P
    {.bits.chip = CHIP_RED, .bits.index = 2, .bits.bits = 4}, //  RED_WARM_MIN
    {.bits.chip = CHIP_RED, .bits.index = 2, .bits.bits = 5}, //  RED_WARM_MID
    {.bits.chip = CHIP_RED, .bits.index = 2, .bits.bits = 6}, //  RED_WARM_MAX
    {.bits.chip = CHIP_RED, .bits.index = 5, .bits.bits = 1}, //  RED_BRIDGE
    {.bits.chip = CHIP_RED, .bits.index = 4, .bits.bits = 4}, //  RED_HEAT
    {.bits.chip = CHIP_RED, .bits.index = 4, .bits.bits = 5}, //  RED_NO_PAN
    {.bits.chip = CHIP_RED, .bits.index = 4, .bits.bits = 6}, //  RED_TIMER
    {.bits.chip = CHIP_RED, .bits.index = 5, .bits.bits = 0}, //  RED_FUTURE_FONC_1
    {.bits.chip = CHIP_RED, .bits.index = 5, .bits.bits = 2}, //  RED_FUTURE_FONC_2
    {.bits.chip = CHIP_RED, .bits.index = 6, .bits.bits = 5}, //  RED_TIMER_INC
    {.bits.chip = CHIP_RED, .bits.index = 6, .bits.bits = 4}, //  RED_TIMER_MID
    {.bits.chip = CHIP_RED, .bits.index = 6, .bits.bits = 3}, //  RED_TIMER_DEC
    {.bits.chip = CHIP_RED, .bits.index = 6, .bits.bits = 2}, //  RED_PAUSE
    {.bits.chip = CHIP_RED, .bits.index = 6, .bits.bits = 1}, //  RED_POWER
    {.bits.chip = CHIP_RED, .bits.index = 6, .bits.bits = 0}, //  RED_LOCK
    {.bits.chip = CHIP_WHITE, .bits.index = 1, .bits.bits = 0}, //  WHITE_SLIDER_0
    {.bits.chip = CHIP_WHITE, .bits.index = 1, .bits.bits = 1}, //  WHITE_SLIDER_1
    {.bits.chip = CHIP_WHITE, .bits.index = 1, .bits.bits = 2}, //  WHITE_SLIDER_2
    {.bits.chip = CHIP_WHITE, .bits.index = 1, .bits.bits = 3}, //  WHITE_SLIDER_3
    {.bits.chip = CHIP_WHITE, .bits.index = 1, .bits.bits = 4}, //  WHITE_SLIDER_4
    {.bits.chip = CHIP_WHITE, .bits.index = 1, .bits.bits = 5}, //  WHITE_SLIDER_5
    {.bits.chip = CHIP_WHITE, .bits.index = 1, .bits.bits = 6}, //  WHITE_SLIDER_6
    {.bits.chip = CHIP_WHITE, .bits.index = 2, .bits.bits = 0}, //  WHITE_SLIDER_7
    {.bits.chip = CHIP_WHITE, .bits.index = 2, .bits.bits = 1}, //  WHITE_SLIDER_8
    {.bits.chip = CHIP_WHITE, .bits.index = 2, .bits.bits = 2}, //  WHITE_SLIDER_9
    {.bits.chip = CHIP_WHITE, .bits.index = 2, .bits.bits = 3}, //  WHITE_SLIDER_P
    {.bits.chip = CHIP_WHITE, .bits.index = 3, .bits.bits = 0}, //  WHITE_BAR_0
    {.bits.chip = CHIP_WHITE, .bits.index = 3, .bits.bits = 1}, //  WHITE_BAR_1
    {.bits.chip = CHIP_WHITE, .bits.index = 3, .bits.bits = 2}, //  WHITE_BAR_2
    {.bits.chip = CHIP_WHITE, .bits.index = 3, .bits.bits = 3}, //  WHITE_BAR_3
    {.bits.chip = CHIP_WHITE, .bits.index = 3, .bits.bits = 4}, //  WHITE_BAR_4
    {.bits.chip = CHIP_WHITE, .bits.index = 3, .bits.bits = 5}, //  WHITE_BAR_5
    {.bits.chip = CHIP_WHITE, .bits.index = 3, .bits.bits = 6}, //  WHITE_BAR_6
    {.bits.chip = CHIP_WHITE, .bits.index = 4, .bits.bits = 0}, //  WHITE_BAR_7
    {.bits.chip = CHIP_WHITE, .bits.index = 4, .bits.bits = 1}, //  WHITE_BAR_8
    {.bits.chip = CHIP_WHITE, .bits.index = 4, .bits.bits = 2}, //  WHITE_BAR_9
    {.bits.chip = CHIP_WHITE, .bits.index = 4, .bits.bits = 3}, //  WHITE_BAR_P
    {.bits.chip = CHIP_WHITE, .bits.index = 2, .bits.bits = 4}, //  WHITE_WARM_MIN
    {.bits.chip = CHIP_WHITE, .bits.index = 2, .bits.bits = 5}, //  WHITE_WARM_MID
    {.bits.chip = CHIP_WHITE, .bits.index = 2, .bits.bits = 6}, //  WHITE_WARM_MAX
    {.bits.chip = CHIP_WHITE, .bits.index = 5, .bits.bits = 1}, //  WHITE_BRIDGE
    {.bits.chip = CHIP_WHITE, .bits.index = 4, .bits.bits = 4}, //  WHITE_HEAT
    {.bits.chip = CHIP_WHITE, .bits.index = 4, .bits.bits = 5}, //  WHITE_NO_PAN
    {.bits.chip = CHIP_WHITE, .bits.index = 4, .bits.bits = 6}, //  WHITE_TIMER
    {.bits.chip = CHIP_WHITE, .bits.index = 5, .bits.bits = 0}, //  WHITE_FUTURE_FONC_3
    {.bits.chip = CHIP_WHITE, .bits.index = 5, .bits.bits = 2}, //  WHITE_FUTURE_FONC_4
    {.bits.chip = CHIP_WHITE, .bits.index = 6, .bits.bits = 5}, //  WHITE_TIMER_INC
    {.bits.chip = CHIP_WHITE, .bits.index = 6, .bits.bits = 4}, //  WHITE_TIMER_MID
    {.bits.chip = CHIP_WHITE, .bits.index = 6, .bits.bits = 3}, //  WHITE_TIMER_DEC
    {.bits.chip = CHIP_WHITE, .bits.index = 6, .bits.bits = 2}, //  WHITE_PAUSE
    {.bits.chip = CHIP_WHITE, .bits.index = 6, .bits.bits = 1}, //  WHITE_POWER
    {.bits.chip = CHIP_WHITE, .bits.index = 6, .bits.bits = 0}, //  WHITE_LOCK
    {.bits.chip = CHIP_DISPLAY, .bits.index = 1, .bits.bits = seg_a},  //  DISPLAY_LOW_A
    {.bits.chip = CHIP_DISPLAY, .bits.index = 1, .bits.bits = seg_b},  //  DISPLAY_LOW_B
    {.bits.chip = CHIP_DISPLAY, .bits.index = 1, .bits.bits = seg_c},  //  DISPLAY_LOW_C
    {.bits.chip = CHIP_DISPLAY, .bits.index = 1, .bits.bits = seg_d},  //  DISPLAY_LOW_D
    {.bits.chip = CHIP_DISPLAY, .bits.index = 1, .bits.bits = seg_e},  //  DISPLAY_LOW_E
    {.bits.chip = CHIP_DISPLAY, .bits.index = 1, .bits.bits = seg_f},  //  DISPLAY_LOW_F
    {.bits.chip = CHIP_DISPLAY, .bits.index = 1, .bits.bits = seg_g},  //  DISPLAY_LOW_G
    {.bits.chip = CHIP_DISPLAY, .bits.index = 1, .bits.bits = seg_dp}, //  DISPLAY_LOW_DP
    {.bits.chip = CHIP_DISPLAY, .bits.index = 2, .bits.bits = seg_a},  //  DISPLAY_HIGH_A
    {.bits.chip = CHIP_DISPLAY, .bits.index = 2, .bits.bits = seg_b},  //  DISPLAY_HIGH_B
    {.bits.chip = CHIP_DISPLAY, .bits.index = 2, .bits.bits = seg_c},  //  DISPLAY_HIGH_C
    {.bits.chip = CHIP_DISPLAY, .bits.index = 2, .bits.bits = seg_d},  //  DISPLAY_HIGH_D
    {.bits.chip = CHIP_DISPLAY, .bits.index = 2, .bits.bits = seg_e},  //  DISPLAY_HIGH_E
    {.bits.chip = CHIP_DISPLAY, .bits.index = 2, .bits.bits = seg_f},  //  DISPLAY_HIGH_F
    {.bits.chip = CHIP_DISPLAY, .bits.index = 2, .bits.bits = seg_g},  //  DISPLAY_HIGH_G
    {.bits.chip = CHIP_DISPLAY, .bits.index = 2, .bits.bits = seg_dp}  //  DISPLAY_HIGH_DP
};

const uint8_t display_char_table[] =
{
    (dbit(seg_a) | dbit(seg_b) | dbit(seg_c) | dbit(seg_d) | dbit(seg_e) | dbit(seg_f)), // 0
    (dbit(seg_b) | dbit(seg_c)), // 1
    (dbit(seg_a) | dbit(seg_b) | dbit(seg_d) | dbit(seg_e) | dbit(seg_g)), // 2
    (dbit(seg_a) | dbit(seg_b) | dbit(seg_c) | dbit(seg_d) | dbit(seg_g)), // 3
    (dbit(seg_b) | dbit(seg_c) | dbit(seg_f) | dbit(seg_g)), // 4
    (dbit(seg_a) | dbit(seg_c) | dbit(seg_d) | dbit(seg_f) | dbit(seg_g)), // 5
    (dbit(seg_a) | dbit(seg_c) | dbit(seg_d) | dbit(seg_e) | dbit(seg_f) | dbit(seg_g)), // 6
    (dbit(seg_a) | dbit(seg_b) | dbit(seg_c) | dbit(seg_f)), // 7
    (dbit(seg_a) | dbit(seg_b) | dbit(seg_c) | dbit(seg_d) | dbit(seg_e) | dbit(seg_f) | dbit(seg_g)), // 8
    (dbit(seg_a) | dbit(seg_b) | dbit(seg_c) | dbit(seg_d) | dbit(seg_f) | dbit(seg_g)), // 9
    (dbit(seg_a) | dbit(seg_b) | dbit(seg_c) | dbit(seg_e) | dbit(seg_f) | dbit(seg_g)), // A
    (dbit(seg_c) | dbit(seg_d) | dbit(seg_e) | dbit(seg_f) | dbit(seg_g)), // B
    (dbit(seg_a) | dbit(seg_d) | dbit(seg_e) | dbit(seg_f)), // C
    (dbit(seg_b) | dbit(seg_c) | dbit(seg_d) | dbit(seg_e) | dbit(seg_g)), // D
    (dbit(seg_a) | dbit(seg_d) | dbit(seg_e) | dbit(seg_f) | dbit(seg_g)), // E
    (dbit(seg_a) | dbit(seg_e) | dbit(seg_f) | dbit(seg_g)), // F
    (dbit(seg_g)),// -
    (dbit(seg_d) | dbit(seg_g)), // =
    (dbit(seg_d) | dbit(seg_e) | dbit(seg_f)), // L
    (dbit(seg_c) | dbit(seg_d) | dbit(seg_e) | dbit(seg_g)), // o
    (dbit(seg_a) | dbit(seg_b) | dbit(seg_e) | dbit(seg_f) | dbit(seg_g)), // P
    (dbit(seg_e) | dbit(seg_g)), // R
    (dbit(seg_b) | dbit(seg_d) | dbit(seg_f) | dbit(seg_g)), // U
    (dbit(seg_d)),// _
    (dbit(seg_b) | dbit(seg_c) | dbit(seg_e) | dbit(seg_f) | dbit(seg_g)), // H
    (dbit(seg_a) | dbit(seg_b) | dbit(seg_c) | dbit(seg_e) | dbit(seg_f)), // Bridge
    (dbit(seg_c) | dbit(seg_d) | dbit(seg_e)), // WARM u
    (dbit(seg_a) | dbit(seg_d) | dbit(seg_g)), // = _DUAL
    0  // ' ' off
};

volatile uint16_t DisplayVideoBuffer[7][NUMBER_OF_CHIP];
volatile uint16_t DisplayCmdBuffer[2][NUMBER_OF_CHIP];
/*************************************************************************/
/*************************************************************************/
/*************************************************************************/
void Delay_Xus(volatile uint8_t t)
{
    while(t)
    {
        t--;
    }
}
/*************************************************************************/
void CalcParityBit(uint16_t *ptr)
{
    uint8_t i, temp;

    temp = *ptr;
    *ptr |= (uint16_t)1 << 8; // load parity bit "odd"
    for(i = 0; i < 8; i++)
    {
        if(temp & 1)
        {
            *ptr ^= (uint16_t)1 << 8; // calc. parity
        }
        temp >>= 1;
    }
}
/*************************************************************************/
void SendUartData(uint16_t *byte)
{
    volatile uint8_t i;
    volatile uint16_t send_byte[NUMBER_OF_CHIP];

    send_byte[0] = byte[0] << 1;
    send_byte[1] = byte[1] << 1;
    send_byte[2] = byte[2] << 1;

    portDISABLE_INTERRUPTS();

    for(i = 0; i < 10; i++)
    {
        CHIP_A_PIN = send_byte[0] & 1;
        CHIP_B_PIN = send_byte[1] & 1;
        CHIP_C_PIN = send_byte[2] & 1;
        send_byte[0] >>= 1;
        send_byte[1] >>= 1;
        send_byte[2] >>= 1;
        Delay_Xus(BIT_DELAY_TIME);
    }
    CHIP_A_PIN = CHIP_B_PIN = CHIP_C_PIN = 1;
    //Delay_Xus(BIT_DELAY_TIME);
    portENABLE_INTERRUPTS();
}
/*************************************************************************/
void Display_SendData(void)
{
    SendUartData(DisplayVideoBuffer[0]);
    SendUartData(DisplayVideoBuffer[1]);
    SendUartData(DisplayVideoBuffer[2]);
    SendUartData(DisplayVideoBuffer[3]);
    SendUartData(DisplayVideoBuffer[4]);
    SendUartData(DisplayVideoBuffer[5]);
    SendUartData(DisplayVideoBuffer[6]);
}
/*************************************************************************/
void Display_SendCmd(void)
{
    SendUartData(DisplayCmdBuffer[0]);
    SendUartData(DisplayCmdBuffer[1]);
}
/*************************************************************************/
void Display_PowerOnTest(void)
{
    uint8_t i;

    CHIP_A_PIN = 1;
    CHIP_B_PIN = 1;
    CHIP_C_PIN = 1;

    for(i = 0; i < NUMBER_OF_CHIP; i++)
    {
        DisplayVideoBuffer[0][i] = 0x08;
        CalcParityBit(&DisplayVideoBuffer[0][i]);
        DisplayCmdBuffer[0][i] = 0x18;
        CalcParityBit(&DisplayCmdBuffer[0][i]);
    }

    Display_ContrastWrite(CHIP_RED, LOW_CONTRAST_CMD);
    Display_ContrastWrite(CHIP_WHITE, LOW_CONTRAST_CMD);
    Display_ContrastWrite(CHIP_DISPLAY, HIGH_CONTRAST_CMD);

    for(i = 0; i < NUMBER_OF_ICON; i++)
    {
        Display_IconWrite(i, false); // All icon Off
    }
}
/****************************************************************************/
void Display_CharacterWrite(DispSel_t disp, Character_t value)
{
    uint8_t chip = display_table[disp].bits.chip;
    uint8_t index = display_table[disp].bits.index;
    DisplayVideoBuffer[index][chip] = display_char_table[value];
    CalcParityBit(&DisplayVideoBuffer[index][chip]);
}
/****************************************************************************/
void Display_IconWrite(IconSel_t icon, bool on_off)
{
    uint8_t chip = icon_table[icon].bits.chip;
    uint8_t index = icon_table[icon].bits.index;
    uint8_t bits = icon_table[icon].bits.bits;
    if(on_off)
    {
        DisplayVideoBuffer[index][chip] |= (1 << bits);
    }
    else
    {
        DisplayVideoBuffer[index][chip] &= ~(1 << bits);
    }
    CalcParityBit(&DisplayVideoBuffer[index][chip]);
}
/****************************************************************************/
void Display_IconToggle(IconSel_t icon)
{
    uint8_t chip = icon_table[icon].bits.chip;
    uint8_t index = icon_table[icon].bits.index;
    uint8_t bits = icon_table[icon].bits.bits;
    DisplayVideoBuffer[index][chip] ^= (1 << bits);
    CalcParityBit(&DisplayVideoBuffer[index][chip]);
}
/****************************************************************************/
void Display_ContrastWrite(ChipSel_t sel, uint8_t value)
{
    DisplayCmdBuffer[1][sel] = value;
    if(sel == CHIP_DISPLAY)
    {
        DisplayCmdBuffer[1][sel] &= ~0x1;
    }
    CalcParityBit(&DisplayCmdBuffer[1][sel]);
}
/****************************************************************************/
void Display_SliderWrite(ChipSel_t sel, uint8_t slider_value, bool on_off)
{
    uint8_t i, j;
    uint8_t chip;
    uint8_t index;
    uint8_t bits;
    if(sel == CHIP_RED)
    {
        i = RED_SLIDER_0;
        j = RED_SLIDER_P;
        chip = icon_table[RED_SLIDER_0].bits.chip;
        slider_value += i;
    }
    else
    {
        i = WHITE_SLIDER_0;
        j = WHITE_SLIDER_P;
        chip = icon_table[WHITE_SLIDER_P].bits.chip;
        slider_value += i;
    }
    for(; i <= j; i++)
    {
        index = icon_table[i].bits.index;
        bits = icon_table[i].bits.bits;

        if(slider_value >= i)
        {
            if(on_off)
            {
                DisplayVideoBuffer[index][chip] |= (1 << bits);
            }
            else
            {
                DisplayVideoBuffer[index][chip] &= ~(1 << bits);
            }
        }
        else
        {
            if(on_off)
            {
                DisplayVideoBuffer[index][chip] &= ~(1 << bits);
            }
            else
            {
                DisplayVideoBuffer[index][chip] |= (1 << bits);
            }
        }
        CalcParityBit(&DisplayVideoBuffer[index][chip]);
    }
}
/****************************************************************************/
void Display_BarWrite(ChipSel_t sel, uint8_t bar_value, bool on_off)
{
    uint8_t i, j;
    uint8_t chip;
    uint8_t index;
    uint8_t bits;
    if(sel == CHIP_RED)
    {
        i = RED_BAR_0;
        j = RED_BAR_P;
        chip = icon_table[RED_BAR_0].bits.chip;
        bar_value += i;
    }
    else
    {
        i = WHITE_BAR_0;
        j = WHITE_BAR_P;
        chip = icon_table[WHITE_BAR_P].bits.chip;
        bar_value += i;
    }
    for(; i <= j; i++)
    {
        index = icon_table[i].bits.index;
        bits = icon_table[i].bits.bits;

        if(bar_value >= i)
        {
            if(on_off)
            {
                DisplayVideoBuffer[index][chip] |= (1 << bits);
            }
            else
            {
                DisplayVideoBuffer[index][chip] &= ~(1 << bits);
            }
        }
        else
        {
            if(on_off)
            {
                DisplayVideoBuffer[index][chip] &= ~(1 << bits);
            }
            else
            {
                DisplayVideoBuffer[index][chip] |= (1 << bits);
            }
        }
        CalcParityBit(&DisplayVideoBuffer[index][chip]);
    }
}
/****************************************************************************/
/****************************************************************************/
/****************************************************************************/