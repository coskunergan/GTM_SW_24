
//#define MASTER_BOARD_ACTIVE

#define SLIDER_IGNORE_COUNT  3
#define TOUCH_SEND_COUNT   3
#define KEY_LONG_PRESS_COUNT_LIMIT 2  // 1 sn

#define BEEP_ON(x)     {REG_ADDR = 0x33;REG_DATA |= (0x80);REG_ADDR = 0;PWM3_L_L=x;PWM3_L_H=x;PWM3_H_L=x;PWM3_H_H=x;}
#define BEEP_OFF()    {REG_ADDR = 0x33;REG_DATA &= ~(0x80);REG_ADDR = 0;PA0=0;}

#define CHIP_A_PIN    PC1 //red
#define CHIP_B_PIN    PC2 //white
#define CHIP_C_PIN    PC0 //display
