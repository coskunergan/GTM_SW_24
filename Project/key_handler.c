/*
 *  Key Handler Library
 *
 *  Created on: Agu 08, 2022
 *
 *  Author: Coskun ERGAN
 */

#include "key_handler.h"

const TouchKey_t TouchKey_Table[] =
{
    /*00*/KEY_TIMER_MINDER,
    /*01*/KEY_TIMER_DEC,
    /*02*/KEY_UNDEFINE,
    /*03*/KEY_UNDEFINE,
    /*04*/KEY_UNDEFINE,
    /*05*/KEY_UNDEFINE,
    /*06*/KEY_UNDEFINE,
    /*07*/KEY_UNDEFINE,
    /*08*/KEY_UNDEFINE,
    /*09*/KEY_UNDEFINE,
    /*10*/KEY_LOCK,
    /*11*/KEY_TIMER_ZONE,
    /*12*/KEY_UNDEFINE,
    /*13*/KEY_UNDEFINE,
    /*14*/KEY_UNDEFINE,
    /*15*/KEY_UNDEFINE,
    /*16*/KEY_WARM_MAX,
    /*17*/KEY_WARM_MID,
    /*18*/KEY_UNDEFINE,
    /*19*/KEY_UNDEFINE,
    /*20*/KEY_WARM_MIN,
    /*21*/KEY_SLIDER_P,
    /*22*/KEY_SLIDER_9,
    /*23*/KEY_SLIDER_8,
    /*24*/KEY_SLIDER_7,
    /*25*/KEY_SLIDER_6,
    /*26*/KEY_SLIDER_5,
    /*27*/KEY_SLIDER_4,
    /*28*/KEY_UNDEFINE,
    /*29*/KEY_UNDEFINE,
    /*30*/KEY_SLIDER_3,
    /*31*/KEY_SLIDER_2,
    /*32*/KEY_UNDEFINE,
    /*33*/KEY_SLIDER_1,
    /*34*/KEY_SLIDER_0,
    /*35*/KEY_TIMER_INC,
    /*36*/KEY_UNDEFINE,
    /*37*/KEY_UNDEFINE,
    /*38*/KEY_UNDEFINE,
    /*38*/KEY_UNDEFINE,
    /*40*/KEY_UNDEFINE,
    /*41*/KEY_UNDEFINE,
    /*42*/KEY_PAUSE,
    /*43*/KEY_POWER,
    /*44*/KEY_UNDEFINE,
    /*45*/KEY_UNDEFINE,
    /*46*/KEY_UNDEFINE,
    /*47*/KEY_UNDEFINE
};

/****************************************************************************/
/****************************************************************************/
/****************************************************************************/
TouchKey_t Get_Key_Table(uint64_t key_binary)
{
    TouchKey_t key_value = KEY_RELEASE;
    uint8_t i, j = 0;

    for(i = 0; i < 47; i++)
    {
        if(key_binary & 0x1)
        {
            key_value = TouchKey_Table[i];
            j++;
        }
        key_binary >>= 1;
    }
    if(j == 2)
    {
        switch(key_value)
        {
            case KEY_SLIDER_0:
                key_value = KEY_SLIDER_1;
                break;
            case KEY_SLIDER_1:
                key_value = KEY_SLIDER_2;
                break;
            case KEY_SLIDER_2:
                key_value = KEY_SLIDER_3;
                break;
            case KEY_SLIDER_3:
                key_value = KEY_SLIDER_4;
                break;
            case KEY_SLIDER_4:
                key_value = KEY_SLIDER_5;
                break;
            case KEY_SLIDER_5:
                key_value = KEY_SLIDER_6;
                break;
            case KEY_SLIDER_6:
                key_value = KEY_SLIDER_7;
                break;
            case KEY_SLIDER_7:
                key_value = KEY_SLIDER_8;
                break;
            case KEY_SLIDER_8:
                key_value = KEY_SLIDER_9;
                break;
            case KEY_SLIDER_9:
                key_value = KEY_SLIDER_P;
                break;
            default:
                key_value = KEY_FAIL;
                break;
        }
    }
    else if(j > 2)
    {
        key_value = KEY_FAIL;
    }
    return key_value;
}
/****************************************************************************/
/****************************************************************************/
/****************************************************************************/