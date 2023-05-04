/*
 *  CTS Headers
 *
 *  Created on: Agu 08, 2022
 *
 *  Author: Coskun ERGAN
 */

#ifndef __KEY_TOUCH_HANDLER_H
#define __KEY_TOUCH_HANDLER_H

#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>

typedef enum
{
    KEY_UNDEFINE = 0,
    KEY_RELEASE,
    KEY_SLIDER_0,
    KEY_SLIDER_1,
    KEY_SLIDER_2,
    KEY_SLIDER_3,
    KEY_SLIDER_4,
    KEY_SLIDER_5,
    KEY_SLIDER_6,
    KEY_SLIDER_7,
    KEY_SLIDER_8,
    KEY_SLIDER_9,
    KEY_SLIDER_P,
    KEY_TIMER_ZONE,
    KEY_BRIDGE,
    KEY_WARM_MIN,
    KEY_WARM_MID,
    KEY_WARM_MAX,
    KEY_TIMER_INC,
    KEY_TIMER_MINDER,
    KEY_TIMER_DEC,
    KEY_POWER,
    KEY_PAUSE,
    KEY_LOCK,
    KEY_FAIL,
    KEY_POWER_LONG,
    KEY_LOCK_LONG, 
    KEY_TIMER_INC_LONG,
    KEY_TIMER_DEC_LONG,
    NUMBER_OF_KEY
} TouchKey_t;

TouchKey_t Get_Key_Table(uint64_t key_binary);

#endif

