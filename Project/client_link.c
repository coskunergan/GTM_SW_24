/*
 *  Client Link Library
 *
 *  Created on: May 05, 2023
 *
 *  Author: Coskun ERGAN
 */


#include <stdlib.h>
#include <stdbool.h>
#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"
#include "client_link.h"
#include "i2c_int_master.h"
#include "crc16.h"

typedef enum
{
    LINK_SETUP_RESET = 0,
    LINK_SETUP_WAIT,
    LINK_SETUP_SEND_ADDR_L,
    LINK_SETUP_READ_DATA_L,
    LINK_SETUP_READ_DATA_RESULT_L,
    LINK_SETUP_NEXT_LINK_L,
    LINK_SETUP_SEND_ADDR_R,
    LINK_SETUP_READ_DATA_R,
    LINK_SETUP_READ_DATA_RESULT_R,
    LINK_SETUP_NEXT_LINK_R,
    LINK_SETUP_READ_LOOP,
    LINK_SETUP_WRITE_LOOP,
    LINK_SETUP_FAIL
} LinkSetup_t;

volatile Tx_Frame_t tx_frames[TOTAL_ZONE_NUMBER];
volatile Rx_Frame_t rx_frames[TOTAL_ZONE_NUMBER];

uint8_t procces_delay_ms;
LinkSetup_t link_setup_step;

uint8_t client;
bool r_ok;
bool l_ok;
uint8_t try_cnt;
FrameError_t error;
uint8_t number_of_r_zone;
uint8_t number_of_l_zone;
uint8_t lost_frame_cnt;
uint8_t lost_frame_adr;
uint16_t crc;
bool procces_flag;

/*-----------------------------------------------------------*/

void Link_Init(void)
{
    procces_delay_ms = POWER_ON_DELAY_MS;
    link_setup_step = LINK_SETUP_RESET;
    error = NO_FRAME_ERR;
    l_ok = false;
    r_ok = false;
    try_cnt = 0;
    client = 1;
    number_of_r_zone = NUMBER_OF_R_ZONE;
    number_of_l_zone = NUMBER_OF_L_ZONE;
    lost_frame_cnt = 0;
    lost_frame_adr = 0;

    for(uint8_t i = 0; i < TOTAL_ZONE_NUMBER; i++)
    {
        rx_frames[i].frame = FRAME_WRITE_LEDS;
        rx_frames[i].slider.value = 0xF;
        rx_frames[i].led1 = 0xFF;
        rx_frames[i].led2 = 0xFF;
        rx_frames[i].led3 = 0x03;
        rx_frames[i].crc = CaclCRC16((uint8_t *)&rx_frames[i], 5);
    }
}

/*-----------------------------------------------------------*/

void Link_Tick_Ms(void)
{
    if(procces_delay_ms)
    {
        if(--procces_delay_ms == 0)
        {
            procces_flag = true;
        }
    }
}

/*-----------------------------------------------------------*/

static void Sent_Set_Adr(uint8_t client)
{
    rx_frames[0].frame = FRAME_ADR_SET;
    rx_frames[0].slider.value = client;
    rx_frames[0].led1 = 0xFF;
    rx_frames[0].led2 = 0xFF;
    rx_frames[0].led3 = 0xFF;
    rx_frames[0].crc = CaclCRC16((uint8_t *)&rx_frames[0], 5);
    vI2CMasterWriteData(0xFF, (uint8_t *)&rx_frames[0], 7);
}

/*-----------------------------------------------------------*/

static void Sent_Next_Link(uint8_t client)
{
    rx_frames[0].frame = FRAME_NEXT_LINK;
    rx_frames[0].slider.value = 0xFF;
    rx_frames[0].led1 = 0xFF;
    rx_frames[0].led2 = 0xFF;
    rx_frames[0].led3 = 0xFF;
    rx_frames[0].crc = CaclCRC16((uint8_t *)&rx_frames[0], 5);
    vI2CMasterWriteData(client << 1, (uint8_t *)&rx_frames[0], 7);
}

/*-----------------------------------------------------------*/

static void Sent_Leds_Frame(uint8_t client)
{
    rx_frames[client - 1].frame = FRAME_WRITE_LEDS;
    rx_frames[client - 1].slider.value = 0x10 + client;
    rx_frames[client - 1].crc = CaclCRC16((uint8_t *)&rx_frames[client - 1], 5);
    vI2CMasterWriteData(client << 1, (uint8_t *)&rx_frames[client - 1], 7);
}

/*-----------------------------------------------------------*/

static void Sent_Read_Adr(uint8_t client)
{
    tx_frames[client - 1].crc = 0;
    vI2CMasterReadData(client << 1, (uint8_t *)&tx_frames[client - 1], 4);
}

/*-----------------------------------------------------------*/

void Link_Procces(void)
{
    if(procces_flag)
    {
        procces_flag = false;
        switch(link_setup_step)
        {
            case LINK_SETUP_RESET:
                CLR_SDA();
                CLR_SCL();
                procces_delay_ms = 250;
                link_setup_step = LINK_SETUP_WAIT;
                break;
            case LINK_SETUP_WAIT:
                SET_SDA();
                SET_SCL();
                procces_delay_ms = 25;
                link_setup_step = LINK_SETUP_SEND_ADDR_L;
                break;
            case LINK_SETUP_SEND_ADDR_L:
                procces_delay_ms = 50;
                if(number_of_l_zone)
                {
                    Sent_Set_Adr(client);
                    link_setup_step = LINK_SETUP_READ_DATA_L;
                }
                else
                {
                    client = 1;
                    link_setup_step = LINK_SETUP_SEND_ADDR_R;
                }
                break;
            case LINK_SETUP_SEND_ADDR_R:
                procces_delay_ms = 50;
                if(number_of_r_zone)
                {
                    Sent_Set_Adr(client + R_ZONE_OFFSET);
                    link_setup_step = LINK_SETUP_READ_DATA_R;
                }
                else
                {
                    link_setup_step = LINK_SETUP_READ_LOOP;
                }
                break;
            case LINK_SETUP_READ_DATA_L:
                procces_delay_ms = 50;
                Sent_Read_Adr(client);
                link_setup_step = LINK_SETUP_READ_DATA_RESULT_L;
                break;
            case LINK_SETUP_READ_DATA_RESULT_L:
                procces_delay_ms = 50;
                if(tx_frames[client - 1].crc == CaclCRC16((uint8_t *)&tx_frames[client - 1], 2))
                {
                    --number_of_l_zone;
                    ++client;
                    try_cnt = 0;
                    link_setup_step = LINK_SETUP_NEXT_LINK_L;
                }
                else if(++try_cnt > FRAME_TRY_COUNT)
                {
                    link_setup_step = LINK_SETUP_FAIL;
                }
                else
                {
                    link_setup_step = LINK_SETUP_SEND_ADDR_L;
                }
                break;
            case LINK_SETUP_NEXT_LINK_L:
                procces_delay_ms = 50;
                Sent_Next_Link(client - 1);
                link_setup_step = LINK_SETUP_SEND_ADDR_L;
                break;
            case LINK_SETUP_FAIL:
                procces_delay_ms = 250;
                break;
            case LINK_SETUP_READ_LOOP:
                procces_delay_ms = 25;
                link_setup_step = LINK_SETUP_WRITE_LOOP;
                Sent_Read_Adr(client);
                break;
            case LINK_SETUP_WRITE_LOOP:
                procces_delay_ms = 25;
                link_setup_step = LINK_SETUP_READ_LOOP;
                rx_frames[0].led1 = 0xFF;
                rx_frames[0].led2 = 0xFF;
                rx_frames[0].led3 = 0x03;              
                Sent_Leds_Frame(client);
                if(++client > TOTAL_ZONE_NUMBER)
                {
                    client = 1;
                }
                break;
            default:
                break;
        }
    }
}

/*-----------------------------------------------------------*/
