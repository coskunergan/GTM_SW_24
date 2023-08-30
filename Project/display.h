/*
 *  Display Headers
 *
 *  Created on: Apr 25, 2020
 *
 *  Author: Coskun ERGAN
 */

#ifndef __DISPLAY_H
#define __DISPLAY_H

#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include "BF7615BM44LJTX.h"
#include "define.h"

#define DISPLAY_TIME_LOW DISP_LOW
#define DISPLAY_TIME_HIGH DISP_HIGH

#define CONTRAST_CMD_DISPLAY    0xF5
#define CONTRAST_CMD_WHITE      0x13
#define CONTRAST_CMD_RED        0x13

#define seg_a	0
#define seg_b	1
#define seg_c	2
#define seg_d	3
#define seg_e	4
#define seg_f	5
#define seg_g	6
#define seg_dp  7
#define dbit(x)  ((uint8_t)1<<x)

typedef enum
{
    RED_SLIDER_0 = 0,
    RED_SLIDER_1,
    RED_SLIDER_2,
    RED_SLIDER_3,
    RED_SLIDER_4,
    RED_SLIDER_5,
    RED_SLIDER_6,
    RED_SLIDER_7,
    RED_SLIDER_8,
    RED_SLIDER_9,
    RED_SLIDER_P,
    RED_BAR_0,
    RED_BAR_1,
    RED_BAR_2,
    RED_BAR_3,
    RED_BAR_4,
    RED_BAR_5,
    RED_BAR_6,
    RED_BAR_7,
    RED_BAR_8,
    RED_BAR_9,
    RED_BAR_P,
    RED_WARM_MIN,
    RED_WARM_MID,
    RED_WARM_MAX,
    RED_BRIDGE,
    RED_HEAT,
    RED_NO_PAN,
    RED_TIMER_ZONE,
    RED_FUTURE_FONC_1,
    RED_FUTURE_FONC_2,
    RED_TIMER_INC,
    RED_TIMER_MINDER,
    RED_TIMER_DEC,
    RED_PAUSE,
    RED_POWER,
    RED_LOCK,
    WHITE_SLIDER_0,
    WHITE_SLIDER_1,
    WHITE_SLIDER_2,
    WHITE_SLIDER_3,
    WHITE_SLIDER_4,
    WHITE_SLIDER_5,
    WHITE_SLIDER_6,
    WHITE_SLIDER_7,
    WHITE_SLIDER_8,
    WHITE_SLIDER_9,
    WHITE_SLIDER_P,
    WHITE_BAR_0,
    WHITE_BAR_1,
    WHITE_BAR_2,
    WHITE_BAR_3,
    WHITE_BAR_4,
    WHITE_BAR_5,
    WHITE_BAR_6,
    WHITE_BAR_7,
    WHITE_BAR_8,
    WHITE_BAR_9,
    WHITE_BAR_P,
    WHITE_WARM_MIN,
    WHITE_WARM_MID,
    WHITE_WARM_MAX,
    WHITE_BRIDGE,
    WHITE_HEAT,
    WHITE_NO_PAN,
    WHITE_TIMER_ZONE,
    WHITE_FUTURE_FONC_1,
    WHITE_FUTURE_FONC_2,
    WHITE_TIMER_INC,
    WHITE_TIMER_MINDER,
    WHITE_TIMER_DEC,
    WHITE_PAUSE,
    WHITE_POWER,
    WHITE_LOCK,
    DISPLAY_LOW_A,
    DISPLAY_LOW_B,
    DISPLAY_LOW_C,
    DISPLAY_LOW_D,
    DISPLAY_LOW_E,
    DISPLAY_LOW_F,
    DISPLAY_LOW_G,
    DISPLAY_LOW_DP,
    DISPLAY_HIGH_A,
    DISPLAY_HIGH_B,
    DISPLAY_HIGH_C,
    DISPLAY_HIGH_D,
    DISPLAY_HIGH_E,
    DISPLAY_HIGH_F,
    DISPLAY_HIGH_G,
    DISPLAY_HIGH_DP,
    NUMBER_OF_ICON
} IconSel_t;

typedef enum
{
    _0 = 0,
    _1,
    _2,
    _3,
    _4,
    _5,
    _6,
    _7,
    _8,
    _9,
    _A,
    _B,
    _C,
    _D,
    _E,
    _F,
    _MINUS,
    _EQUAL,
    _L,
    _o,
    _P,
    _R,
    _U,
    __,
    _H,
    _BRIDGE,
    _WARM,
    _DUAL,
    _NULL
} Character_t;

typedef enum
{
    CHIP_RED = 0,
    CHIP_WHITE,
    CHIP_DISPLAY,
    NUMBER_OF_CHIP
} ChipSel_t;

typedef enum
{
    DISP_LOW = 0,
    DISP_HIGH,
    NUMBER_OF_DISPLAY
} DispSel_t;

typedef union
{
    uint8_t Value;
    struct
    {
        uint8_t bits: 3;
        uint8_t index: 3;
        uint8_t chip: 2;
    } bits;
} DisplayIconTableByte_t;

typedef union
{
    uint8_t Value;
    struct
    {
        uint8_t index: 4;
        uint8_t chip: 4;
    } bits;
} DisplayTableByte_t;

void Display_SendData(void);
void Display_SendCmd(void);
void Display_PowerOnTest(void);
void Display_CharacterWrite(DispSel_t disp, Character_t value);
void Display_IconWrite(IconSel_t icon, bool on_off);
void Display_IconToggle(IconSel_t icon);
void Display_ContrastWrite(ChipSel_t sel, uint8_t value);
void Display_SliderWrite(ChipSel_t sel, uint8_t slider_value, bool on_off);
void Display_BarWrite(ChipSel_t sel, uint8_t bar_value, bool on_off);

#endif

