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

typedef enum
{
    LINK_SETUP_RESET = 0,
    LINK_SETUP_WAIT,
    LINK_SETUP_SEND_ADDR,
    LINK_SETUP_READ_DATA,
    LINK_SETUP_READY,
    LINK_SETUP_FAIL
} LinkSetup_t;

volatile Tx_Frame_t tx_frames[TOTAL_ZONE_NUMBER];
volatile Rx_Frame_t rx_frames[TOTAL_ZONE_NUMBER];

uint8_t procces_delay;
LinkSetup_t link_setup_step;

uint8_t slave_adr;
bool r_ok;
bool l_ok;
uint8_t try_cnt;
FrameError_t error;
uint8_t number_of_r_zone;
uint8_t number_of_l_zone;
uint8_t lost_frame_cnt;
uint8_t lost_frame_adr;
bool procces_flag;

/*-----------------------------------------------------------*/

void Link_Init(void)
{
    procces_delay = PROCCES_MS(POWER_ON_DELAY_MS);
    link_setup_step = LINK_SETUP_RESET;
    error = NO_FRAME_ERR;
    l_ok = false;
    r_ok = false;
    try_cnt = 0;
    slave_adr = 1;
    number_of_r_zone = NUMBER_OF_R_ZONE;
    number_of_l_zone = NUMBER_OF_L_ZONE;
    lost_frame_cnt = 0;
    lost_frame_adr = 0;
}

/*-----------------------------------------------------------*/

void Link_Tick_Ms(void)
{
    if(procces_delay)
    {
        if(--procces_delay == 0)
        {
            procces_flag = true;
        }
    }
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
                PE2 = 0;
                procces_delay = 250;
                link_setup_step = LINK_SETUP_WAIT;
                break;
            case LINK_SETUP_WAIT:
                PE2 = 1;
                procces_delay = 30;
                link_setup_step = LINK_SETUP_SEND_ADDR;
                break;
            case LINK_SETUP_SEND_ADDR:
                procces_delay = 50;
                if(number_of_r_zone || number_of_l_zone)
                {
                    //Sent_Set_Adr(slave_adr);

                    if(number_of_l_zone)
                    {
                        //if(Sent_Read_Adr(slave_adr))
                        {
                            number_of_l_zone--;
                            l_ok = true;
                            if(number_of_l_zone)
                            {
                                //Sent_Next_Link(slave_adr);
                            }
                        }
                        //else if(slave_adr > 1)
                        {
                            //Sent_Next_Link(slave_adr - 1);
                        }
                    }
                    else
                    {
                        l_ok = true;
                    }
                    if(number_of_r_zone)
                    {
                        // if(Sent_Read_Adr(slave_adr + R_ZONE_OFFSET))
                        {
                            number_of_r_zone--;
                            r_ok = true;
                            if(number_of_r_zone)
                            {
                                //Sent_Next_Link(slave_adr + R_ZONE_OFFSET);
                            }
                        }
                        //else if(slave_adr > 1)
                        {
                            //Sent_Next_Link(slave_adr + (R_ZONE_OFFSET - 1));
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
                        link_setup_step = LOST_CONNECT_ERR;
                    }
                }
                else
                {
                    link_setup_step = LINK_SETUP_READY;
                }
                break;
            case LINK_SETUP_READ_DATA:
                procces_delay = 50;
                break;
            case LINK_SETUP_FAIL:
                procces_delay = 250;
                break;
            case LINK_SETUP_READY:
            default:
            {
                procces_delay = PROCCES_MS(FRAME_WAIT_DELAY_MS);
            }
            break;
        }
    }
}

/*-----------------------------------------------------------*/
