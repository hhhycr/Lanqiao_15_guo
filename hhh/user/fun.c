#include "fun.h"
u32 fre_R40,fre_PA3;
float R37_volt;
//
k_t k1,k2,k3,k4;

//系统状态
u8 sys_state,ui;
bool run_wait;
//速度和距离相关参数
float R=1.0f,V;
u8 B=10;
float total_dis;
float single_dis[199];

//剩余点数
 u8 left_point;

 //累计行程和累计运行时长
 float TS;
 u32 TT;

//参数选择
bool now_para;

//占空比设置
u8 duty_a,duty_b;
uint16_t ccr_a,ccr_b;

//当前坐标
u8 now_point = 0;
u8 led_num;

//路径追踪: seg_index=当前段序号, seg_accum=当前段已走距离
u8 seg_index;
float seg_accum;

//实时插值坐标
float cur_x,cur_y;

u8 read_k1() { return HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_0);}
u8 read_k2() { return HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_1);}
u8 read_k3() { return HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_2);}
u8 read_k4() { return HAL_GPIO_ReadPin(GPIOA,GPIO_PIN_0);}


void Key_ALL_Init()
{
	Key_Init(&k1,read_k1,0);
	Key_Init(&k2,read_k2,0);
	Key_Init(&k3,read_k3,0);
	Key_Init(&k4,read_k4,0);
}

void Key_ALL_Scan()
{
	Key_Scan(&k1);
	Key_Scan(&k2);
	Key_Scan(&k3);
	Key_Scan(&k4);

	u8 k_e[4] = {Get_event(&k1),Get_event(&k2),Get_event(&k3),Get_event(&k4)};

	// B3+B4 组合键: 行程界面+空闲状态下, 同时长按重置TS/TT
	if(ui == 0 && sys_state == 0 && k3.state == S_LONG && k4.state == S_LONG)
	{
		TS = 0;
		TT = 0;
	}

	// B1: 启动按键 - 空闲启动/运行<->等待切换
	if(k_e[0] == K_SHORT)
	{
		if(sys_state == 0 && re_flag == 1)
		{
			// 空闲 -> 运行: 初始化路径追踪
			sys_state = 1;
			run_wait = 0;
			seg_index = 0;
			seg_accum = 0;
			now_point = 0;
			cur_x = (float)nums[0];
			cur_y = (float)nums[1];
		}
		else if(sys_state == 1)
		{
			// 运行 <-> 等待
			run_wait = !run_wait;
		}
	}
	// B2: 界面切换按键
	if(k_e[1] == K_SHORT)
	{
		ui+=1;
		if(ui >2)
		{
			ui = 0;
		}
		if(ui == 1)
		{
			now_para = 0;
		}
		LCD_Clear(Black);
	}
	// B3: 选择按键 (参数界面下切换R/B)
	if(k_e[2] == K_SHORT)
	{
		if(ui == 1)
			now_para = !now_para;
	}
	// B4: 调整按键 (参数界面下调整参数值)
	if(k_e[3] == K_SHORT)
	{
		if(ui == 1)
		{
			if(now_para == 0)
			{
				R+=0.1f;
				if(R > 2.01f)
				{
					R = 1.0f;
				}
			}
			else
			{
				B+=10;
				if(B > 100)
				{
					B = 10;
				}
			}
		}
	}
}


char text[32];
void LCD_Disp()
{
	u32 temp = GPIOC->ODR;
	if( ui == 0)
	{
		sprintf(text,"        DATA        ");
		LCD_DisplayStringLine(Line1,(u8 *)text);

		if(sys_state == 0)
			sprintf(text,"     ST=Idle          ");
		else if(sys_state == 1 && run_wait == 0)
			sprintf(text,"     ST=Busy          ");
		else
			sprintf(text,"     ST=Wait          ");
		LCD_DisplayStringLine(Line3,(u8 *)text);

		sprintf(text,"     CP=%d,%d       ",(int)(cur_x+0.5f),(int)(cur_y+0.5f));
		LCD_DisplayStringLine(Line4,(u8 *)text);

		if(sys_state == 1)
			sprintf(text,"     TP=%d,%d       ",nums[now_point+2],nums[now_point+3]);
		else
			sprintf(text,"     TP=NF          ");
		LCD_DisplayStringLine(Line5,(u8 *)text);

		sprintf(text,"     SE=%.1f        ",V);
		LCD_DisplayStringLine(Line6,(u8 *)text);

		if(sys_state == 1)
			sprintf(text,"     RN=%d          ",left_point);
		else
			sprintf(text,"     RN=NF          ");
		LCD_DisplayStringLine(Line7,(u8 *)text);
	}
	else if(ui == 1)
	{
		sprintf(text,"        PARA        ");
		LCD_DisplayStringLine(Line1,(u8 *)text);
		sprintf(text,"     R=%.1f        ",R);
		LCD_DisplayStringLine(Line3,(u8 *)text);
		sprintf(text,"     B=%d           ",B);
		LCD_DisplayStringLine(Line4,(u8 *)text);
		sprintf(text,"     fre=%d         ",fre_PA3);
		LCD_DisplayStringLine(Line5,(u8 *)text);
	}
	else if(ui == 2)
	{
		sprintf(text,"        RECD        ");
		LCD_DisplayStringLine(Line1,(u8 *)text);
		sprintf(text,"     TS=%.1f        ",TS);
		LCD_DisplayStringLine(Line3,(u8 *)text);
		sprintf(text,"     TT=%d          ",TT);
		LCD_DisplayStringLine(Line4,(u8 *)text);
	}
	GPIOC->ODR = temp;
}


//LED处理
void LED_Proc()
{
	// LD1: 空闲灭, 运行亮, 等待由中断闪烁
	if(sys_state == 1 && run_wait == 0)
		led_num |= 0x01;
	else if(sys_state == 0)
		led_num &= ~0x01;

	// LD5-LD8: 场景指示灯
	led_num &= ~0xF0;
	switch(work_scene)
	{
		case '1': led_num |= 0x10; break;
		case '2': led_num |= 0x20; break;
		case '3': led_num |= 0x40; break;
		case '4': led_num |= 0x80; break;
	}

	LED_Disp(led_num);
}


//驱动控制部分
void Engine_Control(void)
{
	if(!(sys_state == 1 && run_wait == 0))
	{
		__HAL_TIM_SET_COMPARE(&htim16,TIM_CHANNEL_1,0);
		__HAL_TIM_SET_COMPARE(&htim3,TIM_CHANNEL_2,0);
		return;
	}

	if(R37_volt < 0.5f)
	{
		duty_a = 10;
		duty_b = 5;
	}
	else if(R37_volt >= 0.5f && R37_volt < 1.0f)
	{
		duty_a = 30;
		duty_b = 25;
	}
	else if(R37_volt >= 1.0f && R37_volt < 1.5f)
	{
		duty_a = 50;
		duty_b = 45;
	}
	else if(R37_volt >= 1.5f && R37_volt < 2.0f)
	{
		duty_a = 70;
		duty_b = 65;
	}
	else if(R37_volt >= 2.0f && R37_volt < 2.5f)
	{
		duty_a = 90;
		duty_b = 85;
	}
	else
	{
		duty_a = 95;
		duty_b = 90;
	}
	ccr_a = (uint16_t)(duty_a / 100.0 * (__HAL_TIM_GET_AUTORELOAD(&htim16) + 1) + 0.5f);
	ccr_b = (uint16_t)(duty_b / 100.0 * (__HAL_TIM_GET_AUTORELOAD(&htim3) + 1) + 0.5f);
	__HAL_TIM_SET_COMPARE(&htim16,TIM_CHANNEL_1,ccr_a);
	__HAL_TIM_SET_COMPARE(&htim3,TIM_CHANNEL_2,ccr_b);
}


//获取速度
void Speed_test(void)
{
	if(sys_state == 1 && run_wait == 0)
	{
		V = (3.14f*R*fre_R40)/100.0f + (float)B;
	}
	else
	{
		V = 0.0f;
	}
}


//实时插值当前位置坐标
void Update_Position(void)
{
	if(sys_state == 1 && run_wait == 0 && seg_index < (count/2 - 1))
	{
		float t = 0;
		if(single_dis[seg_index] > 0.01f)
			t = seg_accum / single_dis[seg_index];
		if(t > 1.0f) t = 1.0f;
		cur_x = (float)nums[now_point] + t * ((float)nums[now_point+2] - (float)nums[now_point]);
		cur_y = (float)nums[now_point+1] + t * ((float)nums[now_point+3] - (float)nums[now_point+1]);
	}
	// 空闲/等待时 cur_x,cur_y 保持不变
}

//计算距离: 仅在进入运行态时(re_flag)或删除途经地时(dele_flag)触发
//re_flag在空闲态保持, 直到B1按下进入运行态后才被Calcu_dis消费
void Calcu_dis(void)
{
	if((sys_state == 1 && re_flag == 1) || dele_flag == 1)
	{
		total_dis = 0;
		u8 j = 0;
		for(int i = 0; i < count - 2; i += 2)
		{
			int dx = (int)nums[i] - (int)nums[i+2];
			int dy = (int)nums[i+1] - (int)nums[i+3];
			single_dis[j] = sqrtf((float)(dx*dx + dy*dy));
			total_dis += single_dis[j];
			j++;
		}
		// 只清除触发重算的标志, 保留另一个
		if(dele_flag == 1)
			dele_flag = 0;
		else
			re_flag = 0;
	}
}


bool state1,state2;
u32 tim1[2],tim2[2];
void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
	if(htim->Instance == TIM2)
	{
		if(state1 == 0)
		{
			state1 = 1;
			tim1[0] = TIM2->CCR1;
		}
		else if(state1 == 1)
		{
			tim1[1] = TIM2->CCR1;
			u32 diff = (tim1[1] > tim1[0])? tim1[1]-tim1[0] : (4294967295 - tim1[0] + tim1[1]);
			fre_R40 = 1000000/diff;
			state1 = 0;
		}
	}
	if(htim->Instance == TIM15)
	{
		if(state2 == 0)
		{
			state2 = 1;
			tim2[0] = TIM15->CCR2;
		}
		else if(state2 == 1)
		{
			tim2[1] = TIM15->CCR2;
			u16 diff = (tim2[1] > tim2[0])? tim2[1]-tim2[0] : (65535 - tim2[0] + tim2[1]);
			fre_PA3 = 1000000/diff;
			state2 = 0;
		}
	}
}



void Main_P()
{
	Update_Position();
	LCD_Disp();
	ADC_Proc(&hadc2,&R37_volt);
	Key_ALL_Scan();
	Speed_test();
	Scene_config();
	Engine_Control();
	Calcu_dis();
	LED_Proc();
}


//TIM17 通用定时器 - 2ms周期
u32 tim17_tick;
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
	if(htim->Instance == TIM17)
	{
		tim17_tick++;

		// 运行状态下累积行驶距离和路径追踪
		if(sys_state == 1 && run_wait == 0)
		{
			TS += V * 0.002f;
			seg_accum += V * 0.002f;

			// 检查是否到达下一个途经点
			if(seg_index < (count/2 - 1))
			{
				if(seg_accum >= single_dis[seg_index])
				{
					seg_accum -= single_dis[seg_index]; // 超出部分带入下一段
					now_point += 2;
					left_point -= 1;
					seg_index++;

					// 到达目的地
					if(left_point == 0)
					{
						cur_x = (float)nums[now_point];
						cur_y = (float)nums[now_point+1];
						nums[0] = nums[now_point];
						nums[1] = nums[now_point+1];
						sys_state = 0;
						run_wait = 0;
						now_point = 0;
						seg_index = 0;
						seg_accum = 0;
					}
				}
			}

			// 累计运行时长, 每1秒递增
			if(tim17_tick % 500 == 0)
				TT += 1;
		}

		// 等待状态 LD1 闪烁 (0.2s亮, 0.2s灭)
		if(sys_state == 1 && run_wait == 1)
		{
			if(tim17_tick % 100 == 0)
				led_num ^= 0x01;
		}
	}
}
