#include "user.h"
u16 nums[MAX_DATA] = {0,0};
int count;
bool re_flag;
bool dele_flag;
u8 work_scene='1';

void LED_Disp(u8 led)
{
	HAL_GPIO_WritePin(GPIOD,GPIO_PIN_2,GPIO_PIN_SET);
	HAL_GPIO_WritePin(GPIOC,0xff00,GPIO_PIN_SET);
	HAL_GPIO_WritePin(GPIOC,led<<8,GPIO_PIN_RESET);
	HAL_GPIO_WritePin(GPIOD,GPIO_PIN_2,GPIO_PIN_RESET);
}


char uart_re[Uart_Max];

//DMA回调函数 - 严格按赛题格式解析，未定义指令返回Error
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
	if(huart->Instance == USART1)
	{
		u8 handled = 0;

		if(Size > 0 && Size < Uart_Max)
		{
			// 场景配置: [1] ~ [4], 严格3字节
			if(!handled && Size == 3 && uart_re[0] == '[' && uart_re[2] == ']')
			{
				handled = 1;
				if(uart_re[1] >= '1' && uart_re[1] <= '4')
				{
					work_scene = uart_re[1];
					if(sys_state == 1)
						printf("Got it");
					else
						printf("Device offline");
				}
				else
				{
					printf("Error");
				}
			}

			// 查询设备状态: ?, 严格1字节
			if(!handled && Size == 1 && uart_re[0] == '?')
			{
				handled = 1;
				if(sys_state == 0)
					printf("Idle");
				else if(run_wait == 0)
					printf("Busy");
				else
					printf("Wait");
			}

			// 查询设备位置: #, 严格1字节
			if(!handled && Size == 1 && uart_re[0] == '#')
			{
				handled = 1;
				printf("(%d,%d)",(int)(cur_x+0.5f),(int)(cur_y+0.5f));
			}

			// 删除途经地: {x,y}
			if(!handled && Size > 3 && uart_re[0] == '{' && uart_re[Size-1] == '}')
			{
				handled = 1;
				uart_re[Size] = '\0';
				int num1, num2;
				if(sscanf(uart_re, "{%d,%d}", &num1, &num2) == 2
					&& num1 >= 0 && num1 <= 999 && num2 >= 0 && num2 <= 999)
				{
					int found = 0;
					for(int i = 0; i < count; i += 2)
					{
						if(nums[i] == num1 && nums[i+1] == num2)
						{
							found = 1;
							for(int j = i; j < count - 2; j++)
								nums[j] = nums[j + 2];
							count -= 2;
							break;
						}
					}
					if(found)
					{
						dele_flag = 1;
						left_point -= 1;
						printf("Got it");
					}
					else
					{
						printf("Nonexistent");
					}
				}
				else
				{
					printf("Error");
				}
			}

			// 设置途经地/目的地坐标: (x,y,...)
			if(!handled && Size > 0 && uart_re[0] == '(' && uart_re[Size-1] == ')')
			{
				handled = 1;
				if(sys_state != 0)
				{
					printf("Busy");
				}
				else
				{
					uart_re[Size] = '\0';
					char *ptr = uart_re + 1;
					int has_error = 0;
					count = 2;
					re_flag = 0;

					while(count < MAX_DATA && *ptr != '\0' && *ptr != ')' && !has_error)
					{
						int num, n;
						if(sscanf(ptr, "%d%n", &num, &n) == 1)
						{
							char *next_char = ptr + n;
							if((*next_char == ',' || *next_char == ')' || *next_char == '\0')
								&& num >= 0 && num <= 999)
							{
								nums[count++] = num;
								ptr = next_char;
								if(*ptr == ',') ptr++;
							}
							else
							{
								has_error = 1;
							}
						}
						else
						{
							has_error = 1;
						}
					}

					if(!has_error && count > 2 && count % 2 == 0)
					{
						re_flag = 1;
						left_point = count/2 - 1;
						printf("Got it");
					}
					else
					{
						printf("Error");
						count = 0;
					}
				}
			}

			// 未定义的指令或错误格式 → Error
			if(!handled)
			{
				printf("Error");
			}
		}

		// 重启 DMA 接收
		HAL_UARTEx_ReceiveToIdle_DMA(huart, (u8 *)uart_re, Uart_Max);
	}
}


// 场景配置表 - 使用查表法替代if-else
typedef struct {
	uint16_t pa6_arr;  // PA6的ARR值
	uint16_t pa7_arr;  // PA7的ARR值
} SceneConfig;

// 场景配置表（索引0对应场景1）
SceneConfig scene_table[4] = {
	{1000-1, 1000-1},  // 场景1: PA6=1kHz, PA7=1kHz
	{250-1,  1000-1},  // 场景2: PA6=4kHz, PA7=1kHz
	{1000-1, 250-1},  // 场景3: PA6=1kHz, PA7=4kHz
	{250-1,  250-1},  // 场景4: PA6=4kHz, PA7=4kHz
};

void Scene_config(void)
{
	// 新的查表法实现
	int scene_idx = work_scene - '1';  // '1'->0, '2'->1, ...
	if(scene_idx >= 0 && scene_idx < 4)
	{
		SceneConfig cfg = scene_table[scene_idx];
		__HAL_TIM_SET_PRESCALER(&htim16, 79);
			__HAL_TIM_SET_AUTORELOAD(&htim16, cfg.pa6_arr);
			htim16.Instance->EGR |= TIM_EGR_UG;
		__HAL_TIM_SET_PRESCALER(&htim3, 79);
			__HAL_TIM_SET_AUTORELOAD(&htim3, cfg.pa7_arr);
			htim3.Instance->EGR |= TIM_EGR_UG;
	}
}


int fputc(int ch ,FILE * f)
{
	HAL_UART_Transmit(&huart1,(u8 *)&ch,1,30);
	return ch;
}


void PA6_Pwm(u16 ARR,u16 CCR)
{
	__HAL_TIM_SET_AUTORELOAD(&htim16,ARR);
	__HAL_TIM_SET_COMPARE(&htim16 ,TIM_CHANNEL_1,CCR);
}

void PA7_Pwm(u16 ARR,u16 CCR)
{
	__HAL_TIM_SET_AUTORELOAD(&htim3,ARR);
	__HAL_TIM_SET_COMPARE(&htim3 ,TIM_CHANNEL_2,CCR);
}


void ADC_Proc(ADC_HandleTypeDef *hadc,float * adc_volt)
{
	HAL_ADC_Start(hadc);
	u16 adc_value = HAL_ADC_GetValue(hadc);
	*adc_volt = 3.3f*adc_value / 4095.0f;
}
