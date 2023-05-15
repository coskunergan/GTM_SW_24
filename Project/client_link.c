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
    LINK_SETUP_SEND_ADDR,
    LINK_SETUP_READ_DATA_L,
    LINK_SETUP_READ_DATA_RESULT_L,
    LINK_SETUP_PREV_LINK_L,
    LINK_SETUP_NEXT_LINK_L,
    LINK_SETUP_READ_DATA_R,
    LINK_SETUP_READ_DATA_RESULT_R,
    LINK_SETUP_PREV_LINK_R,
    LINK_SETUP_NEXT_LINK_R,
    LINK_SETUP_CONDITION_CHECK,
    LINK_READ_LOOP,
    LINK_READ_RESULT,
    LINK_WRITE_LOOP
} LinkSetup_t;

volatile Read_Frame_t read_frames[TOTAL_ZONE_NUMBER];
volatile Write_Frame_t write_frames[TOTAL_ZONE_NUMBER];

volatile Read_Frame_t read_temp_frame;
volatile Write_Frame_t write_temp_frame;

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

    for(uint8_t i = 0; i < TOTAL_ZONE_NUMBER; i++)
    {
        write_frames[i].frame = FRAME_WRITE_LEDS;
        write_frames[i].slider.value = 0x1F;
        write_frames[i].led1 = i + 1;
        write_frames[i].led2 = 0xFF;
        write_frames[i].led3 = 0x03;
        write_frames[i].crc = CaclCRC16((uint8_t *)&write_frames[i], 5);
    }
}

/*-----------------------------------------------------------*/

void Link_Tick_Ms(void)
{
    if(vI2CMasterGetState() == I2C_IDLE)
    {
        if(procces_delay_ms)
        {
            if(--procces_delay_ms == 0)
            {
                procces_flag = true;
            }
        }
    }
}

/*-----------------------------------------------------------*/

static void Sent_Set_Adr(uint8_t client)
{
    write_temp_frame.frame = FRAME_ADR_SET;
    write_temp_frame.slider.value = client;
    write_temp_frame.led1 = 0xFF;
    write_temp_frame.led2 = 0xFF;
    write_temp_frame.led3 = 0xFF;
    write_temp_frame.crc = CaclCRC16((uint8_t *)&write_temp_frame, 5);
    vI2CMasterWriteData(0xFF, (uint8_t *)&write_temp_frame, 7);
}

/*-----------------------------------------------------------*/

static void Sent_Next_Link(uint8_t client)
{
    write_temp_frame.frame = FRAME_NEXT_LINK;
    write_temp_frame.slider.value = 0x1F;
    write_temp_frame.led1 = 0xFF;
    write_temp_frame.led2 = 0xFF;
    write_temp_frame.led3 = 0xFF;
    write_temp_frame.crc = CaclCRC16((uint8_t *)&write_temp_frame, 5);
    vI2CMasterWriteData(client << 1, (uint8_t *)&write_temp_frame, 7);
}

/*-----------------------------------------------------------*/

static void Sent_Leds_Frame(uint8_t client)
{
    write_frames[client - 1].frame = FRAME_WRITE_LEDS;
    write_frames[client - 1].crc = CaclCRC16((uint8_t *)&write_frames[client - 1], 5);
    if(NUMBER_OF_L_ZONE != 0 && client > NUMBER_OF_L_ZONE)
    {
        vI2CMasterWriteData((client + (R_ZONE_OFFSET - NUMBER_OF_L_ZONE)) << 1, (uint8_t *)&write_frames[client - 1], 7);
    }
    else
    {
        vI2CMasterWriteData(client << 1, (uint8_t *)&write_frames[client - 1], 7);
    }
}

/*-----------------------------------------------------------*/

static void Sent_Read_Adr(uint8_t client)
{
    read_temp_frame.crc = 0;
    vI2CMasterReadData(client << 1, (uint8_t *)&read_temp_frame, 4);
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
                procces_delay_ms = CLIENT_RESET_DELAY_MS;
                error = NO_FRAME_ERR;
                l_ok = true;
                r_ok = true;
                try_cnt = 0;
                client = 0;
                number_of_r_zone = NUMBER_OF_R_ZONE;
                number_of_l_zone = NUMBER_OF_L_ZONE;
                lost_frame_cnt = 0;
                lost_frame_adr = 0;
                CLR_SDA();
                CLR_SCL();
                link_setup_step = LINK_SETUP_WAIT;
                break;
            case LINK_SETUP_WAIT:
                SET_SCL();
                procces_delay_ms = 25;
                link_setup_step = LINK_SETUP_CONDITION_CHECK;
                SET_SDA();
                break;
            case LINK_SETUP_CONDITION_CHECK:
                procces_delay_ms = 1;
                if(number_of_r_zone || number_of_l_zone)
                {
                    link_setup_step = LINK_SETUP_SEND_ADDR;
                    if(l_ok && r_ok)
                    {
                        ++client;
                        try_cnt = 0;
                        r_ok = l_ok = false;
                    }
                    else if(++try_cnt > FRAME_TRY_COUNT)
                    {
                        link_setup_step = LINK_SETUP_RESET;
                    }
                }
                else
                {
                    link_setup_step = LINK_READ_LOOP;
                }
                break;
            case LINK_SETUP_SEND_ADDR:
                procces_delay_ms = SETUP_SEPERATE_DELAY_MS;
                Sent_Set_Adr(client);
                if(number_of_l_zone)
                {
                    link_setup_step = LINK_SETUP_READ_DATA_L;
                }
                else
                {
                    l_ok = true;
                    if(number_of_r_zone)
                    {
                        link_setup_step = LINK_SETUP_READ_DATA_R;
                    }
                }
                break;
            /////////////////// L Console ///////////////////////////
            case LINK_SETUP_READ_DATA_L:
                procces_delay_ms = 1;
                Sent_Read_Adr(client);
                link_setup_step = LINK_SETUP_READ_DATA_RESULT_L;
                break;
            case LINK_SETUP_READ_DATA_RESULT_L:
                procces_delay_ms = SETUP_SEPERATE_DELAY_MS;
                if(read_temp_frame.crc == CaclCRC16((uint8_t *)&read_temp_frame, 2))
                {
                    --number_of_l_zone;
                    l_ok = true;
                    if(number_of_l_zone)
                    {
                        link_setup_step = LINK_SETUP_NEXT_LINK_L;
                    }
                    else
                    {
                        if(number_of_r_zone)
                        {
                            link_setup_step = LINK_SETUP_READ_DATA_R;
                        }
                        else
                        {
                            r_ok = true;
                            link_setup_step = LINK_SETUP_CONDITION_CHECK;
                        }
                    }
                }
                else if(client > 1)
                {
                    link_setup_step = LINK_SETUP_PREV_LINK_L;
                }
                else
                {
                    if(number_of_r_zone)
                    {
                        link_setup_step = LINK_SETUP_READ_DATA_R;
                    }
                    else
                    {
                        r_ok = true;
                        link_setup_step = LINK_SETUP_CONDITION_CHECK;
                    }
                }
                break;
            case LINK_SETUP_NEXT_LINK_L:
                procces_delay_ms = SETUP_SEPERATE_DELAY_MS;
                Sent_Next_Link(client);
                if(number_of_r_zone)
                {
                    link_setup_step = LINK_SETUP_READ_DATA_R;
                }
                else
                {
                    r_ok = true;
                    link_setup_step = LINK_SETUP_CONDITION_CHECK;
                }
                break;
            case LINK_SETUP_PREV_LINK_L:
                procces_delay_ms = SETUP_SEPERATE_DELAY_MS;
                Sent_Next_Link(client - 1);
                if(number_of_r_zone)
                {
                    link_setup_step = LINK_SETUP_READ_DATA_R;
                }
                else
                {
                    r_ok = true;
                    link_setup_step = LINK_SETUP_CONDITION_CHECK;
                }
                break;
            /////////////////// R Console ///////////////////////////
            case LINK_SETUP_READ_DATA_R:
                procces_delay_ms = 1;
                Sent_Read_Adr(client + R_ZONE_OFFSET);
                link_setup_step = LINK_SETUP_READ_DATA_RESULT_R;
                break;
            case LINK_SETUP_READ_DATA_RESULT_R:
                procces_delay_ms = SETUP_SEPERATE_DELAY_MS;
                if(read_temp_frame.crc == CaclCRC16((uint8_t *)&read_temp_frame, 2))
                {
                    --number_of_r_zone;
                    r_ok = true;
                    if(number_of_r_zone)
                    {
                        link_setup_step = LINK_SETUP_NEXT_LINK_R;
                    }
                    else
                    {
                        link_setup_step = LINK_SETUP_CONDITION_CHECK;
                    }
                }
                else if(client > 1)
                {
                    link_setup_step = LINK_SETUP_PREV_LINK_R;
                }
                else
                {
                    link_setup_step = LINK_SETUP_CONDITION_CHECK;
                }
                break;
            case LINK_SETUP_NEXT_LINK_R:
                procces_delay_ms = SETUP_SEPERATE_DELAY_MS;
                Sent_Next_Link(client + R_ZONE_OFFSET);
                link_setup_step = LINK_SETUP_CONDITION_CHECK;
                break;
            case LINK_SETUP_PREV_LINK_R:
                procces_delay_ms = SETUP_SEPERATE_DELAY_MS;
                Sent_Next_Link(client + (R_ZONE_OFFSET - 1));
                link_setup_step = LINK_SETUP_CONDITION_CHECK;
                break;
            //////////////////////////////////////////////
            case LINK_READ_LOOP:
                procces_delay_ms = 1;
                if(number_of_l_zone)
                {
                    client = number_of_l_zone;
                    --number_of_l_zone;
                    link_setup_step = LINK_READ_RESULT;
                    Sent_Read_Adr(client);
                }
                else if(number_of_r_zone)
                {
                    client = number_of_r_zone + NUMBER_OF_L_ZONE;
                    --number_of_r_zone;
                    link_setup_step = LINK_READ_RESULT;
                    Sent_Read_Adr(client + (R_ZONE_OFFSET - NUMBER_OF_L_ZONE));
                }
                else
                {
                    number_of_r_zone = NUMBER_OF_R_ZONE;
                    number_of_l_zone = NUMBER_OF_L_ZONE;
                    link_setup_step = LINK_READ_LOOP;
                }
                if(lost_frame_cnt > LOST_FRAME_TRY_COUNT)
                {
                    link_setup_step = LINK_SETUP_RESET;
                }
                break;
            case LINK_READ_RESULT:
                procces_delay_ms = LOOP_SEPERATE_DELAY_MS;
                if(read_temp_frame.crc == CaclCRC16((uint8_t *)&read_temp_frame, 2))
                {
                    read_frames[client - 1].slider.value = read_temp_frame.slider.value;
                    read_frames[client - 1].touch = read_temp_frame.touch;
                    if(lost_frame_adr == client)
                    {
                        lost_frame_cnt = 0;
                        lost_frame_adr = 0;
                    }
                    link_setup_step = LINK_WRITE_LOOP;
                }
                else
                {
                    if(lost_frame_adr == 0)
                    {
                        lost_frame_adr = client;
                    }
                    else
                    {
                        if(lost_frame_adr == client)
                        {
                            lost_frame_cnt++;
                        }
                    }
                    link_setup_step = LINK_READ_LOOP;
                }
                break;
            case LINK_WRITE_LOOP:
                procces_delay_ms = LOOP_SEPERATE_DELAY_MS;
                link_setup_step = LINK_READ_LOOP;
                                switch(TOTAL_ZONE_NUMBER)
                {                    
                    case 4:
                        if(client == 4)
                        {
                            Sent_Leds_Frame(1);
                        }
                        else if(client == 3)
                        {
                            Sent_Leds_Frame(4);
                        }
                        else if(client == 2)
                        {
                            Sent_Leds_Frame(3);
                        }                    
                        else //if(client == 1)
                        {
                            Sent_Leds_Frame(2);
                        } 
                        break;
                    case 3:
                        if(client == 3)
                        {
                            Sent_Leds_Frame(1);
                        }
                        else if(client == 2)
                        {
                            Sent_Leds_Frame(3);
                        }
                        else //if(client == 1)
                        {
                            Sent_Leds_Frame(2);
                        }                        
                        break;
                    case 2:
                        Sent_Leds_Frame((client == 2) ? 1 : 2);
                        break;
                    case 1:
                        Sent_Leds_Frame(client);
                        break;
                }
                break;
            default:
                break;
        }
    }

}

/*-----------------------------------------------------------*/
