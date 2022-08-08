/*
 *  CTS Library
 *
 *  Created on: Agu 08, 2022
 *
 *  Author: Coskun ERGAN
 */

#include "ctk_lib.h"

const uint16_t SNS[44] = {SCAN_00, SCAN_01, SCAN_02, SCAN_03, SCAN_04, SCAN_05, SCAN_06, SCAN_07, SCAN_08, SCAN_09, SCAN_10, SCAN_11, SCAN_12, SCAN_13, SCAN_14, SCAN_15, \
                               SCAN_16, SCAN_17, SCAN_18, SCAN_19, SCAN_20, SCAN_21, SCAN_22, SCAN_23, SCAN_24, SCAN_25, SCAN_26, SCAN_27, SCAN_28, SCAN_29, SCAN_30, SCAN_31, \
                               SCAN_32, SCAN_33, SCAN_34, SCAN_35, SCAN_36, SCAN_37, SCAN_38, SCAN_39, SCAN_40, SCAN_41, SCAN_42, SCAN_43
                              };


const uint16_t FTH[48] = {FTH00, FTH01, FTH02, FTH03, FTH04, FTH05, FTH06, FTH07, FTH08, FTH09, FTH10, FTH11, FTH12, FTH13, FTH14, FTH15, \
                               FTH16, FTH17, FTH18, FTH19, FTH20, FTH21, FTH22, FTH23, FTH24, FTH25, FTH26, FTH27, FTH28, FTH29, FTH30, FTH31, \
                               FTH32, FTH33, FTH34, FTH35, FTH36, FTH37, FTH38, FTH39, FTH40, FTH41, FTH42, FTH43, FTH44, FTH45, FTH46, FTH47
                             };

const uint16_t PUIV[48] = {PUIV00, PUIV01, PUIV02, PUIV03, PUIV04, PUIV05, PUIV06, PUIV07, PUIV08, PUIV09, PUIV10, PUIV11, PUIV12, PUIV13, PUIV14, PUIV15, \
                                PUIV16, PUIV17, PUIV18, PUIV19, PUIV20, PUIV21, PUIV22, PUIV23, PUIV24, PUIV25, PUIV26, PUIV27, PUIV28, PUIV29, PUIV30, PUIV31, \
                                PUIV32, PUIV33, PUIV34, PUIV35, PUIV36, PUIV37, PUIV38, PUIV39, PUIV40, PUIV41, PUIV42, PUIV43, PUIV44, PUIV45, PUIV46, PUIV47
                              };

static uint16_t pull_i_value[SNS_NUM] = {255};
static uint8_t  sensor_open[SNS_NUM] = {0};
static uint8_t touch_left_count[SNS_NUM] = {0};
static uint8_t over_p_noise_count[SNS_NUM] = {0};
static uint8_t under_p_noise_count[SNS_NUM] = {0};
static uint8_t over_n_noise_count[SNS_NUM] = 	{0};
static uint8_t under_n_noise_count[SNS_NUM] = {0};
static uint8_t under_2n_noise_count[SNS_NUM] = {0};
static uint8_t n_base_line_reno_count[SNS_NUM] = {0};
static uint16_t n_base_line[SNS_NUM] = {0};
static uint8_t touch_confirm_count[SNS_NUM] = {0};

static uint32_t open_sns_l = 0;
static uint32_t open_sns_h = 0;

static uint16_t raw_data[CH_MAX] = {0};
static uint16_t base_line[CH_MAX] = {1};

static uint8_t CFG_Rb;

static uint8_t parallel_mode = 0;

static bool adjust_done_flag = 0;
static bool ctk_circle_done = 0;
static bool ctk_start_flag = 0;
static bool parallel_init_flag = 1;

static uint8_t sns_next = 0;
static uint8_t adjust_count = 0;
/****************************************************************************/
/****************************************************************************/
/****************************************************************************/
void CTK_CheckConfig(void)
{
    uint8_t i = 0;
    const uint8_t add_cfg_Bit[14] = {0x0E, 0xFF, 0x3F, 0xFF, 0x3F, 0xFF, 0x3F, 0x1F, 0x7E, 0xFF, 0xFF, 0xFF, 0x7F, 0x07};
    const uint16_t cfg_addr[14] = {0x81FF, 0x41FF, 0x41FD, 0x41FB, 0x41F9, 0x41F7, 0x41F5, 0x41F3, 0x41F1, 0x41EF, 0x81FE, 0x81FD, 0x41ED, 0x41EB};

    EA = 0;
    for(i = 0; i < 14; i++)
    {
        SPROG_CMD = 0x88;
        SPROG_ADDR_H = cfg_addr[i] >> 8;
        SPROG_ADDR_L =  cfg_addr[i];
        REG_ADDR = i;
        if((SPROG_RDATA & add_cfg_Bit[i]) != (REG_DATA & add_cfg_Bit[i]))
        {
            SOFT_RST = 0x55;
        }
    }

#if SNS_NUM
    SPROG_CMD = 0x88;
    SPROG_ADDR_H = 0x41;
    SPROG_ADDR_L = 0xDC;
    CFG_Rb = SPROG_RDATA;
#endif

    SPROG_CMD = 0;
    SPROG_ADDR_H = 0;
    SPROG_ADDR_L = 0;

    P2_XH = 0;
    EA = 1;
}
/****************************************************************************/
void CTK_Set_Para(void)
{
    uint8_t i = 0;

    for(i = 0; i < SNS_NUM; i++)
    {
        sensor_open[i] = SNS[i];

        if(sensor_open[i] < 32)
        {
            open_sns_l |= ((uint32_t)0x01) << sensor_open[i];
        }
        else
        {
            open_sns_h |= ((uint32_t)0x01) << (sensor_open[i] - 32);
        }        

        pull_i_value[i] = PUIV[sensor_open[i]];
        raw_data[i] = 0;
    }
}
/****************************************************************************/
void CTK_Init(void)
{
    CTK_CheckConfig();

    EA = 0;    

    CTK_Set_Para();

    TRISB |= ((open_sns_l << 2)  & 0xFC);
    TRISC |= ((open_sns_l >> 2)  & 0x30);
    TRISE |= ((open_sns_l >> 4)  & 0xF0);
    TRISF |= ((open_sns_l >> 12) & 0xFF);
    TRISG |= ((open_sns_l >> 20) & 0x0F);
    TRISH |= ((open_sns_l >> 24) & 0xFF);

    TRISA |= ((open_sns_h << 0)  & 0x0F);
    TRISB |= ((open_sns_h >> 4)  & 0x03);
    TRISC |= ((open_sns_h >> 6)  & 0x0F);
    TRISC |= ((open_sns_h >> 4)  & 0xC0);
    TRISE |= ((open_sns_h >> 12) & 0x0F);

    REG_ADDR = 0x26;
    REG_DATA |= ((open_sns_l) & 0xFF);
    REG_ADDR = 0x27;
    REG_DATA |= ((open_sns_l >> 8) & 0xFF);
    REG_ADDR = 0x28;
    REG_DATA |= ((open_sns_l >> 16) & 0xFF);
    REG_ADDR = 0x29;
    REG_DATA |= ((open_sns_l >> 24) & 0xFF);
    REG_ADDR = 0x51;
    REG_DATA |= ((open_sns_h) & 0xFF);
    REG_ADDR = 0x52;
    REG_DATA |= ((open_sns_h >> 8) & 0xFF);

    CTK_PRS_SW_SET(0);
    CTK_LP_EN_SET(0);
    CTK_RESO_SET(CTK_RESO);
    CTK_PRS_SET(CTK_PRS);
    CTK_DS_SET(CTK_DS);
    CTK_PAR_SET(0);
    CTK_RB_SET(CTK_RB);
    CTK_VTH_SET(CTK_REF);
    CTK_PULL_I_SET(pull_i_value[0]);
    CTK_PRE_CH_SET(1);
    CTK_PRE_DISCH_SET(1);
    CTK_STOP;
    CTK_PD_SET(0);
    CTK_ADDR_SET(sensor_open[0]);
    CTK_IP_CLR;
    CTK_IE_SET;
    CTK_START;
    EA = 1;
}
/****************************************************************************/
void Set_Next_SNS(void)
{
    CTK_PULL_I_SET(pull_i_value[sns_next]);
    CTK_ADDR_SET(sensor_open[sns_next]);
    CTK_START;
}
/****************************************************************************/
void CTK_BF7615BMXX_XXXX_Adjust_Int(void)
{
    if(adjust_count < 3)
    {
        while(1)
        {
            WDT_CTRL = 7;

            if((raw_data[sns_next] >= ADJUST_LINE))
            {
                if(pull_i_value[sns_next] < (511 - ADJUST_STE))
                {
                    pull_i_value[sns_next] += (1 + ADJUST_STE);
                    CTK_PULL_I_SET(pull_i_value[sns_next]);

                    Set_Next_SNS();
                    return;
                }
                else
                {

                    sns_next++;
                    if(sns_next >= SNS_NUM)
                    {
                        sns_next = 0;
                        adjust_count = 0;
                        adjust_done_flag = 1;
                    }

                    Set_Next_SNS();
                    return;
                }
            }
            else
            {
                n_base_line[sns_next] = base_line[sns_next] = raw_data[sns_next];
                sns_next++;
                if(sns_next >= SNS_NUM)
                {
                    if(adjust_count < 3)
                    {
                        adjust_count++;
                    }

                    sns_next = 0;
                    if(pull_i_value[sns_next] > (0))
                    {
                        pull_i_value[sns_next] -= (1);
                        CTK_PULL_I_SET(pull_i_value[sns_next]);//���ü���
                        Set_Next_SNS();
                        return;
                    }

                    Set_Next_SNS();
                    break;
                }

                if(pull_i_value[sns_next] > (0))
                {
                    pull_i_value[sns_next] -= (1);
                    CTK_PULL_I_SET(pull_i_value[sns_next]);//���ü���
                    Set_Next_SNS();
                    return;
                }
                else
                {
                    Set_Next_SNS();
                    return;
                }
            }
        }
    }

    if(adjust_count >= 3)
    {
        while(1)
        {
            WDT_CTRL = 7;

            if((raw_data[sns_next] <= ADJUST_LINE))
            {
                if(pull_i_value[sns_next] > (0))
                {
                    pull_i_value[sns_next] -= (1);
                    CTK_PULL_I_SET(pull_i_value[sns_next]);//���ü���

                    Set_Next_SNS();
                    return;
                }
                else
                {
                    sns_next++;
                    if(sns_next >= SNS_NUM)
                    {
                        sns_next = 0;
                        adjust_count = 0;
                        adjust_done_flag = 1;
                    }
                    Set_Next_SNS();
                    return;
                }
            }
            else
            {
                n_base_line[sns_next] = base_line[sns_next] = raw_data[sns_next];
                sns_next++;
                if(sns_next >= SNS_NUM)
                {
                    sns_next = 0;


                    if(adjust_count < 6)
                    {
                        adjust_count++;
                    }
                    if(adjust_count >= 6)
                    {
                        adjust_count = 0;
                        adjust_done_flag = 1;
                    }
                    Set_Next_SNS();
                    break;
                }

                if(pull_i_value[sns_next] < (511 - ADJUST_STE))
                {
                    pull_i_value[sns_next] += (1 + ADJUST_STE);
                    CTK_PULL_I_SET(pull_i_value[sns_next]);//���ü���
                    Set_Next_SNS();
                    return;
                }
                else
                {
                    Set_Next_SNS();
                    return;
                }
            }
        }
    }
}
/****************************************************************************/
void CTK_ISR() interrupt(12)
{
    uint8_t addr_bak = REG_ADDR;

    CTK_INT_FLAG_CLR;

    CTK_STOP;

    if(parallel_mode == 0)
    {

#if (CS_SW == 1)
        if(adjust_done_flag == 0)
#endif
        {
            EA = 0;
            raw_data[sns_next] = ((unsigned int)CSD_RAWDATAH << 8) | (unsigned int)CSD_RAWDATAL;
            EA = 1;
        }


        if(adjust_done_flag == 0)
        {
            CTK_BF7615BMXX_XXXX_Adjust_Int();
        }
        else
        {
            if(parallel_init_flag == 1)
            {

#if (CS_SW == 1)
                cs_noise = Data_Deal(8, 0, SNS_NUM);
                Set_Next_SNS();
#else

                sns_next++;
                while(sensor_open[sns_next] == 0xFF)
                {
                    CTK_STOP;
                    sns_next++;
                    if(sns_next >= SNS_NUM)
                    {
                        sns_next = 0;
                        ctk_circle_done = 1;
                        break;
                    }
                }
                if(sns_next >= SNS_NUM)
                {
                    sns_next = 0;
                    ctk_circle_done = 1;
                }

                Set_Next_SNS();
#endif

            }
        }
    }
    REG_ADDR = addr_bak;
}
/****************************************************************************/
/****************************************************************************/
/****************************************************************************/