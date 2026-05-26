#include "key.h"


void Key_Init(k_t *k,u8 (*read)(void),u8 active)
{
	k->active = active;
	k->event = K_NONE;
	k->read = read;
	k->state = S_IDLE;
	k->tick = 0;
}



void Key_Scan(k_t *k)
{
	u8 down = (k->read() == k->active);
	u32 now = uwTick;
	
	switch(k->state)
	{
		case S_IDLE:
			if(down)
			{
				k->state = S_DEBOUNCE;
				k->tick = now;
			}
			break;
			
		case S_DEBOUNCE:
			if(down)
			{
				if(now - k->tick >= KEY_DEBOUNCE)
				{
					k->state = S_PRESS;
					k->tick = now;
				}
			}
			else 
			{
				k->state = S_IDLE;
			}
			break;
			
		case S_PRESS:
			if(down)
			{
				if(now - k->tick >= KEY_LONG)
				{
					k->event = K_LONG;
					k->state = S_LONG;
				}
			}
			else 
			{
				k->state = S_WAIT_DOUBLE;
				k->tick = now;
			}
			break;
			
		case S_LONG:
			if(!down)
			{
				k->state = S_IDLE;
				k->event = K_LONG_UP;
			}
			break;
			
		case S_WAIT_DOUBLE:
			if(down)
			{
				k->state = S_IDLE;
				k->event = K_DOUBLE;
			}
			else if(now - k->tick >= KEY_DEBOUNCE)
			{
				k->state = S_IDLE;
				k->event = K_SHORT;
			}
			break;
			
		default:
			k->state = S_IDLE;
		break;
	}
}

u8 Get_event(k_t *k)
{
	u8 e = k->event;
	k->event = K_NONE;
	return e;
}
