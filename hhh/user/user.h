#ifndef __user_h
#define __user_h

#include "headfile.h"
#define Uart_Max 2000
#define MAX_DATA 200
#define Scene1_CCR 100
#define Scene2_CCR 50

void LED_Disp(u8 led);
int fputc(int ch ,FILE * f);
void PA6_Pwm(u16 ARR,u16 CCR);
void PA7_Pwm(u16 ARR,u16 CCR);
void ADC_Proc(ADC_HandleTypeDef *hadc,float * adc_volt);
void Scene_config(void);


extern bool uart_flag;
extern char uart_re[Uart_Max];
extern u16 nums[MAX_DATA];
extern int count;
extern bool re_flag;
extern bool dele_flag;
extern u8 work_scene;


#endif
