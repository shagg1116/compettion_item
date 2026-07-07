#include "PID.h"

//最大输出  3  
//积分限幅  
#define MAX_OUT      1
#define MIN_OUT     -1

#define MAX_INT    0.05
#define MIN_INT   -0.05
//X电机
float Target_X, Actual_X, Out_X;			//目标、实际、输出
float Kp_X=0.009, Ki_X=0.0007, Kd_X=0.005;								//比例、积分、微分
float Error0_X, Error1_X, ErrorInt_X; //本次误差、上次误差、误差积分

//Y电机
float Target_Y, Actual_Y, Out_Y;			//目标、实际、输出
float Kp_Y=0.01, Ki_Y=0.0008, Kd_Y=0.001;								//比例、积分、微分
float Error0_Y, Error1_Y, ErrorInt_Y; //本次误差、上次误差、误差积分


float Position_Pid_Calcu_X(uint16_t Curent_x ,uint16_t Target_x)
{
	
	Error1_X = Error0_X;																//记录上一次误差
			
	Error0_X = Target_x-Curent_x;										//本次误差 = 目标-实际
	ErrorInt_X = ErrorInt_X + Error0_X;										//误差累计

			
			/*  积分限幅  */
	if(ErrorInt_X>0.5){ErrorInt_X=0.5;}
	if(ErrorInt_X<-0.5){ErrorInt_X=-0.5;}
			
	Out_X = Kp_X * Error0_X + Ki_X * ErrorInt_X + Kd_X * (Error0_X-Error1_X);	//输出
	if(Out_X>1){Out_X=MAX_OUT;}
	if(Out_X<-1){Out_X=-MAX_OUT;}
	return Out_X;
}

float Position_Pid_Calcu_Y(uint16_t Curent_y,uint16_t Target_y)
{
	Error1_Y = Error0_Y;																//记录上一次误差	
	Error0_Y = Target_y-Curent_y;										//本次误差 = 目标-实际
	ErrorInt_Y = ErrorInt_Y + Error0_Y;										//误差累计

			
			/*  积分限幅  */
	if(ErrorInt_Y>0.5){ErrorInt_Y=0.5;}
	if(ErrorInt_Y<-0.5){ErrorInt_Y=-0.5;}
			
	Out_Y = Kp_Y * Error0_Y + Ki_Y * ErrorInt_Y + Kd_Y * (Error0_Y-Error1_Y);	//输出
	if(Out_Y>MAX_OUT){Out_Y=MAX_OUT;}
	if(Out_Y<-MAX_OUT){Out_Y=-MAX_OUT;}
	return Out_Y;
}

uint8_t Run_Mode;
#define FIND_RECT  			 0
#define PID_RUNNING	     1
float Pid_out_x,Pid_out_y;
void pi_proc()
{
	process_uart_command();
	if(Basce_3==1 && need_change_direction==0)
	{
		Basce_3=0;
		PID_Start=1;
	}
	if(PID_Start)
	{
		if(center_x!=0)
		{
			//process_uart_command();
			Actual_X = (float)light_x;
			Actual_Y = (float)light_y;
			Target_X = (float)center_x;
			Target_Y = (float)center_y;
			
			Pid_out_x = Position_Pid_Calcu_X(Actual_X,Target_X);
			Pid_out_y = Position_Pid_Calcu_Y(Actual_Y,Target_Y);
			if(fabs(Pid_out_x)<0.1 && fabs(Pid_out_y)<0.1 )
			{
				HAL_GPIO_WritePin(GPIOC,GPIO_PIN_0,GPIO_PIN_SET);
			}
			Step_Motor_Set_Speed_my(-Pid_out_x,-Pid_out_y);
		}
	//	else
		//{
		//	Step_Motor_Set_Speed_my(-1,0);  //Pid不运算
		//}
		
	}
	else
	{
		Actual_X = 0;
		Actual_Y = 0;
		Target_X = 0;
		Target_Y = 0;
		light_x=0;
		light_y=0;
		center_x=0;
		center_y=0;
		Pid_out_x = Position_Pid_Calcu_X(Actual_X,Target_X);
		Pid_out_y = Position_Pid_Calcu_Y(Actual_Y,Target_Y);
	}
	
	
}
