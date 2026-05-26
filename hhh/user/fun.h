#ifndef __fun_h
#define __fun_h

#include "headfile.h"
#define MAX_DATA 200

void Main_P(void);
void Key_ALL_Init(void);

extern u8 sys_state;
extern bool run_wait;
extern u8 left_point;
extern u8 now_point;
extern float cur_x,cur_y;

#endif
