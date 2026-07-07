#ifndef __PID_H__
#define __PID_H__

#include "bsp_system.h"
//X电机
extern float Target_X, Actual_X, Out_X;			//目标、实际、输出
extern float Kp_X, Ki_X, Kd_X;								//比例、积分、微分
extern float Error0_X, Error1_X, ErrorInt_X; //本次误差、上次误差、误差积分

//Y电机
extern float Target_Y, Actual_Y, Out_Y;			//目标、实际、输出
extern float Kp_Y, Ki_Y, Kd_Y;								//比例、积分、微分
extern float Error0_Y, Error1_Y, ErrorInt_Y; //本次误差、上次误差、误差积分
extern float Pid_out_x,Pid_out_y;
extern uint8_t Run_Mode;
void pi_proc(void);

float Position_Pid_Calcu_X(uint16_t Curent_x ,uint16_t Target_x);

float Position_Pid_Calcu_Y(uint16_t Curent_y,uint16_t Target_y);

#endif


