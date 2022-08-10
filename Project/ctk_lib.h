/*
 *  CTS Headers
 *
 *  Created on: Agu 08, 2022
 *
 *  Author: Coskun ERGAN
 */

#ifndef __CTK_LIB_H
#define __CTK_LIB_H

#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include "BF7615BM44LJTX.h"
#include "define.h"

#define CH_MAX 				    22  //1~44
#ifdef MASTER_BOARD_ACTIVE
    #define SNS_NUM 	 		21
#else
    #define SNS_NUM 	 		15
#endif
#define CTK_RESO			    4   //0~7 CTK
#define CTK_DS				    1   //0:24MHz,1:12MHz,2:6MHz,3:4MHz
#define CTK_PRS				    62  //63/62-1~1.5~3MHz,61-400K,40-1MHz,16-2MHz,24-1.5MHz,22-1.6MHz,8-3MHz,4-4MHz,0-6MHz

#define CTK_RB 				    2	//С0:20K,1:40K,2:60K,3:80K,4:150K,5:200K,6:250K,7:300K RB = 60K
#define CTK_REF 			    5	//0~7 (0:1.79V),(1:2.14V),(2:2.47V),(3:2.81V),(4:3.18V),(5:3.48V),(6:3.86V),(7:4.19V);


#define ADJUST_STE 		        0
#define ADJUST_LINE             ((((uint32_t)(0x0001<<(CTK_RESO + 9)))*70)/100)//70%
#define ADJUST_PARA_LINE        ((((uint32_t)(0x0001<<(CTK_PARA_RESO + 9)))*70)/100)//70%

#define FTH_PARA 			    300
#define CTK_PARA_RESO		    CTK_RESO //0~7 CTK
#define CTK_PARA_PRS		    62  //63/62-1~1.5~3MHz,61-400K,40-1MHz,16-2MHz,24-1.5MHz,22-1.6MHz,8-3MHz,4-4MHz,0-6MHz

#define CTK_PARA_RB 		    2   //С0:20K,1:40K,2:60K,3:80K,4:150K,5:200K,6:250K,7:300K RB = 60K
#define CTK_PARA_REF 		    5   //(0:1.81V),(1:2.14V),(2:2.49V),(3:2.83V),(4:3.18V),(5:3.51V),(6:3.86V),(7:4.10V);ע��VCC-VTH>0.5V
#define PAR_NnoiseRenMaxCnt     20
#define PAR_PnoiseRenMaxCnt     20

#define CS_SW					0
#define CS_NOISE 				500
#define CS_FTH_RATE				15
#define FTHD_HY_RATE  			10


#define PUIV00 300
#define PUIV01 300
#define PUIV02 300
#define PUIV03 300
#define PUIV04 300
#define PUIV05 300
#define PUIV06 300
#define PUIV07 300
#define PUIV08 300
#define PUIV09 300
#define PUIV10 300
#define PUIV11 300
#define PUIV12 300
#define PUIV13 300
#define PUIV14 300
#define PUIV15 300
#define PUIV16 300
#define PUIV17 300
#define PUIV18 300
#define PUIV19 300
#define PUIV20 300
#define PUIV21 300
#define PUIV22 300
#define PUIV23 300
#define PUIV24 300
#define PUIV25 300
#define PUIV26 300
#define PUIV27 300
#define PUIV28 300
#define PUIV29 300
#define PUIV30 300
#define PUIV31 300

#define PUIV32 300
#define PUIV33 300
#define PUIV34 300
#define PUIV35 300
#define PUIV36 300
#define PUIV37 300
#define PUIV38 300
#define PUIV39 300

#define PUIV40 300
#define PUIV41 300
#define PUIV42 300
#define PUIV43 300
#define PUIV44 300
#define PUIV45 300
#define PUIV46 300
#define PUIV47 300


#define SCAN_00 34
#define SCAN_01 33
#define SCAN_02 31
#define SCAN_03 30

#define SCAN_04 27
#define SCAN_05 26
#define SCAN_06 25
#define SCAN_07 24

#define SCAN_08 23
#define SCAN_09 22
#define SCAN_10 21
#define SCAN_11 16

#define SCAN_12 17
#define SCAN_13 20

#define SCAN_14 11
#define SCAN_15 10
#define SCAN_16 42
#define SCAN_17 43
#define SCAN_18 0
#define SCAN_19 1

#define SCAN_20 35
#define SCAN_21 23
#define SCAN_22 24
#define SCAN_23 25

#define SCAN_24 26
#define SCAN_25 27
#define SCAN_26 28
#define SCAN_27 29

#define SCAN_28 30
#define SCAN_29 31
#define SCAN_30 8
#define SCAN_31 9

#define SCAN_32 36
#define SCAN_33 37
#define SCAN_34 38
#define SCAN_35 39
#define SCAN_36 40
#define SCAN_37 41
#define SCAN_38 42
#define SCAN_39 43

#define SCAN_40 44
#define SCAN_41 45
#define SCAN_42 46
#define SCAN_43 47

#define FTH00 150
#define FTH01 150
#define FTH02 150
#define FTH03 150
#define FTH04 150
#define FTH05 150
#define FTH06 150
#define FTH07 150
#define FTH08 150
#define FTH09 150
#define FTH10 150
#define FTH11 150
#define FTH12 150
#define FTH13 150
#define FTH14 150
#define FTH15 150
#define FTH16 150
#define FTH17 150
#define FTH18 150
#define FTH19 150
#define FTH20 150
#define FTH21 150
#define FTH22 150
#define FTH23 150
#define FTH24 150
#define FTH25 150
#define FTH26 150
#define FTH27 150
#define FTH28 150
#define FTH29 150
#define FTH30 150
#define FTH31 150
#define FTH32 150
#define FTH33 150
#define FTH34 150
#define FTH35 150
#define FTH36 150
#define FTH37 150
#define FTH38 150
#define FTH39 150
#define FTH40 150
#define FTH41 150
#define FTH42 150
#define FTH43 150
#define FTH44 150
#define FTH45 150
#define FTH46 150
#define FTH47 150

#define TK_LEFT_COUNT 			            2
#define	LONG_KEY_COUNT  		            30000
#define TK_EOT 							    0
#define	TK_COMFIRM_COUNT  	                0

#define RENOVATE_MODE 			            0
#define KEYS_RENOVATE_FLAG_L 	            0xFFFFFFFF
#define KEYS_RENOVATE_FLAG_H 	            0xFFFFFFFF

#define RENOVATE_FTH_RATE 	                6
#define RENOVATE_NTH_RATE		            2
#define TK_RATE_HY  				        8

#define OVER_P_NOISE_MAX_COUNT			    250//30

#define UNDER_P_NOISE_MAX_COUNT			    250//10
#define OVER_N_NOISE_MAX_COUNT			    10

#define	UNDER_N_NOISE_MAX_COUNT		    	5
#define	UNDER_2N_NOISE_MAX_COUNT		    10
#define UNDER_N								3

#define MULTI_KEY_MAX_COUNT					0
#define MULTI_KEY_RST_COUNT					3


#if (RENOVATE_MODE == 1)
#define RENOVATE_MODE1_FTH_RATE 			4
#define WATER_OVER_P_NOISE_MAX_COUNT	    20
#define WATER_FLOW_LEFT_MAX_COUNT			3
#define WATER_FLOW_MAX_COUNT				2
#define WATER_FLOW_RST_COUNT				30
#define WATER_FLOW_RATE		                5
#define N_BASE_LINE_RENO_MAX_COUNT		    50
#endif

#define UN_NORMAL_CHECK 					0
#if UN_NORMAL_CHECK
#define UN_NORMAL_MAX_COUNT					3
#define UN_NORMAL_RECOVER_MAX_COUNT         3
#endif

////////////////////////////////////////////////////////

#define CTK_START 				{CSD_START &= ~0x01;CSD_START |= 0x01;}
#define CTK_STOP 				(CSD_START &= ~0x01)
#define CTK_PULL_I_SET(x)       {PULL_I_SEL = x;SNS_SCAN_CFG2 &= (~0x80);SNS_SCAN_CFG2 |= ((0x100&x)>>1);}
#define CTK_PRS_SW_SET(x)       {SNS_SCAN_CFG1 &= ~(0x40);SNS_SCAN_CFG1 |= (0x40&(((unsigned char)x)<<6));}
#define CTK_LP_EN_SET(x)		{SYS_CLK_CFG &= ~(0x20);SYS_CLK_CFG |= (0x20&(((unsigned char)x)<<5));}
#define CTK_PRS_SET(x) 			{SNS_SCAN_CFG1 &= ~(0x3F);SNS_SCAN_CFG1 |= (0x3F&(x<<0));}
#define CTK_PAR_SET(x) 			{SNS_SCAN_CFG2 &= ~(0x40);SNS_SCAN_CFG2 |= (0x40&(x<<6));}
#define CTK_ADDR_SET(x) 		{SNS_SCAN_CFG2 &= ~(0x3F);SNS_SCAN_CFG2 |= (0x3F&(x<<0));}
#define CTK_RESO_SET(x) 		{SNS_SCAN_CFG3 &= ~(0x70);SNS_SCAN_CFG3 |= (0x70&(x<<4));}
#define CTK_DS_SET(x) 			{SNS_SCAN_CFG3 &= ~(0x0C);SNS_SCAN_CFG3 |= (0x0C&(x<<2));}
#define CTK_PRE_CH_SET(x) 		{SNS_SCAN_CFG3 &= ~(0x02);SNS_SCAN_CFG3 |= (0x02&(x<<1));}
#define CTK_PRE_DISCH_SET(x) 	{SNS_SCAN_CFG3 &= ~(0x01);SNS_SCAN_CFG3 |= (0x01&(x<<0));}
#define CTK_PD_SET(x) 			{REG_ADDR = 0x2D;REG_DATA &= ~0x02;REG_DATA |= (0x02&(x<<1));}
#define CTK_RB_SET(x) 			{REG_ADDR = 0x2B;REG_DATA &= (~0x38);REG_DATA |= (0x38&(x<<3));}
#define CTK_VTH_SET(x) 			{REG_ADDR = 0x2B;REG_DATA &= (~0x07);REG_DATA |= (0x07&(x<<0));}
#define CTK_INT_FLAG_CLR IRCON1 &= ~0x20
#define CTK_IE_SET IEN1 |= 0x20
#define CTK_IE_CLR IEN1 &= ~0x20
#define CTK_IP_SET IPL1 |= 0x20
#define CTK_IP_CLR IPL1 &= ~0x20

void CTK_Init(void);
bool CTK_RunCheck(void);
void CTK_Procces(void);

#endif

