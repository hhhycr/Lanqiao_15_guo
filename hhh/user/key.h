#ifndef __key_h
#define __key_h

#include "headfile.h"

#define KEY_LONG 2000
#define KEY_DOUBLE 200
#define KEY_DEBOUNCE 20


//按键状态
enum {
	S_IDLE = 0,
	S_PRESS,
	S_WAIT_DOUBLE,
	S_LONG,
	S_DEBOUNCE
};


//按键事件 
typedef enum {
	K_LONG=1,
	K_SHORT,
	K_LONG_UP,
	K_DOUBLE,
	K_NONE
}k_event;

//按键结构体
typedef struct {
	u8 event;
	u8 active;
	u8 state;
	u8 (* read)(void);
	u32 tick;
}k_t;

void Key_Init(k_t *k,u8 (*read)(void),u8 active);
void Key_Scan(k_t *k);
u8 Get_event(k_t *k);





#endif
