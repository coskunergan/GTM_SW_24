/*
 *  Client Link Header
 *
 *  Created on: May 05, 2023
 *
 *  Author: Coskun ERGAN
 */

#ifndef CLIENT_LINK_H
#define CLIENT_LINK_H

#include "FreeRTOS.h"

#define NUMBER_OF_R_ZONE     0
#define NUMBER_OF_L_ZONE     4
#define R_ZONE_OFFSET        NUMBER_OF_L_ZONE
#define FRAME_TRY_COUNT      8
#define LOST_FRAME_TRY_COUNT 3

#define POWER_ON_DELAY_MS      250
#define CLIENT_RESET_DELAY_MS  250
#define FRAME_WAIT_DELAY_MS  5 
#define SETUP_SEPERATE_DELAY_MS 10
#define LOOP_SEPERATE_DELAY_MS  5

#define TOTAL_ZONE_NUMBER     (NUMBER_OF_R_ZONE + NUMBER_OF_L_ZONE)
#define PROCCES_MS(t)     (t)

typedef enum
{
    NO_FRAME_TYPE = 0,
    SET_ADR_FRAME,
    NEXT_LINK_FRAME,
    WRITE_LED_FRAME,
} Frame_t;

typedef enum
{
    SLIDER_OFF = 0,
    SLIDER_DOUBLE_COLOR,
    SLIDER_SINGLE_COLOR_RED,
    SLIDER_SINGLE_COLOR_WHITE
} SliderMode_t;

typedef union
{
    uint8_t value;
    struct
    {
        uint8_t slider : 4;
        uint8_t mode  : 4;
    } bits;
} Slider_t;

typedef enum
{
    FRAME_ADR_SET = 1,
    FRAME_NEXT_LINK,
    FRAME_WRITE_LEDS
} Frame_t;

typedef enum
{
    NO_FRAME_ERR = 0,
    LOST_CONNECT_ERR
} FrameError_t;

typedef struct
{
    uint8_t frame;
    Slider_t slider;
    uint8_t led1;
    uint8_t led2;
    uint8_t led3;
    uint16_t crc;
} Write_Frame_t;

typedef struct
{
    Slider_t slider;
    uint8_t touch;
    uint16_t crc;
} Read_Frame_t;

void Link_Init(void);
void Link_Tick_Ms(void);
void Link_Procces(void);

#endif /* ifndef CLIENT_LINK_H */
