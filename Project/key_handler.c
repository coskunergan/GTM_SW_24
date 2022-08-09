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
    /*00*/KEY_UNDEFINE,
    /*01*/KEY_UNDEFINE,
    /*02*/KEY_UNDEFINE,
    /*03*/KEY_UNDEFINE,
    /*04*/KEY_UNDEFINE,
    /*05*/KEY_UNDEFINE,
    /*06*/KEY_UNDEFINE,
    /*07*/KEY_UNDEFINE,
    /*08*/KEY_UNDEFINE,
    /*09*/KEY_UNDEFINE,
    /*10*/KEY_UNDEFINE,
    /*11*/KEY_UNDEFINE,
    /*12*/KEY_UNDEFINE,
    /*13*/KEY_UNDEFINE,
    /*14*/KEY_UNDEFINE,
    /*15*/KEY_UNDEFINE,
    /*16*/KEY_UNDEFINE,
    /*17*/KEY_UNDEFINE,
    /*18*/KEY_UNDEFINE,
    /*19*/KEY_UNDEFINE,
    /*20*/KEY_UNDEFINE,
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
    /*35*/KEY_UNDEFINE,
    /*36*/KEY_UNDEFINE,
    /*37*/KEY_UNDEFINE,
    /*38*/KEY_UNDEFINE,
    /*38*/KEY_UNDEFINE,
    /*40*/KEY_UNDEFINE,
    /*41*/KEY_UNDEFINE,
    /*42*/KEY_UNDEFINE
};

/****************************************************************************/
/****************************************************************************/
/****************************************************************************/
TouchKey_t Get_Key_Table(uint64_t key_binary)
{
    TouchKey_t key_value = KEY_FAIL;
    uint8_t i, j = 0;

    for(i = 0; i < 42; i++)
    {
        if(key_binary & 0x1)
        {
            key_value = TouchKey_Table[i];
            j++;
        }
        key_binary >>= 1;
    }
    if(j > 1)
    {
        key_value = KEY_FAIL;
    }
    return key_value;
}
/****************************************************************************/
/****************************************************************************/
/****************************************************************************/