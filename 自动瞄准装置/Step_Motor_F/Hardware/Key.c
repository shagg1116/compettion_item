#include "Key.h"

uint8_t key_val = 0;
uint8_t key_old = 0;
uint8_t key_down = 0;
uint8_t key_up = 0;

uint8_t key_read(void)
{
	uint8_t temp = 0;
	
//	if(HAL_GPIO_ReadPin(KEY1_GPIO_Port,KEY1_Pin) == GPIO_PIN_RESET)
	if(HAL_GPIO_ReadPin(GPIOE,GPIO_PIN_0) == GPIO_PIN_RESET)
		temp = 1;
	if(HAL_GPIO_ReadPin(GPIOE,GPIO_PIN_1) == GPIO_PIN_RESET)
		temp = 2;
	if(HAL_GPIO_ReadPin(GPIOE,GPIO_PIN_2) == GPIO_PIN_RESET)
		temp = 3;
	if(HAL_GPIO_ReadPin(GPIOE,GPIO_PIN_3) == GPIO_PIN_RESET)
		temp = 4;
	if(HAL_GPIO_ReadPin(GPIOE,GPIO_PIN_4) == GPIO_PIN_RESET)  //kEY_1
		temp = 5;
	if(HAL_GPIO_ReadPin(GPIOE,GPIO_PIN_5) == GPIO_PIN_RESET)		//kEY_2
		temp = 6;
	if(HAL_GPIO_ReadPin(GPIOE,GPIO_PIN_6) == GPIO_PIN_RESET)	//kEY_3
		temp = 7;
	if(HAL_GPIO_ReadPin(GPIOC,GPIO_PIN_13) == GPIO_PIN_RESET)	//kEY_4
		temp = 8;
	return temp;
}

uint8_t Basce_3;

uint8_t Trig_Key1,Trig_Key2,Trig_Key3,Trig_Key4;
uint8_t PID_Start;
void key_proc(void)
{
	key_val = key_read();
	key_down = key_val & (key_val ^ key_old);
	key_up = ~key_val & (key_val ^ key_old);
	key_old = key_val;
	if(key_down==1)
	{
		//my_printf(&huart5,"trig");
		//process_uart_command();
		HAL_GPIO_TogglePin(GPIOC,GPIO_PIN_0);
	}
	else if(key_down==2)
	{
		PID_Start=0;
		Step_Motor_Set_Speed_my(0,0);
	}
	else if(key_down==3)
	{
		Basce_3=1;
		if(need_change_direction)
		{
			Step_Motor_Set_Speed_my(-0.7,0);
		}
		//Step_Motor_Stop();
	}
	else if(key_down==4)
	{
		PID_Start=1;
	}
	else if(key_down==5)
	{
		Trig_Key1=!Trig_Key1;
		PID_Start=0;
		if(Trig_Key1)
		{
			Step_Motor_Set_Speed_my(0.08,0);
			//my_printf(&huart5,"Run");
		}
		else
		{
			Step_Motor_Set_Speed_my(0,0);
			//my_printf(&huart5,"donw");
		}
	}
	
	else if(key_down==6)
	{
		PID_Start=0;
		Trig_Key2=!Trig_Key2;
		if(Trig_Key2)
		{
			Step_Motor_Set_Speed_my(0,0.080);
			//my_printf(&huart5,"Run");
		}
		else
		{
			Step_Motor_Set_Speed_my(0,0);
			//my_printf(&huart5,"donw");
		}
	}
	
	else if(key_down==7)
	{
		PID_Start=0;
		Trig_Key3=!Trig_Key3;
		if(Trig_Key3)
		{
			Step_Motor_Set_Speed_my(-0.1,0);
			//my_printf(&huart5,"Run");
		}
		else
		{
			Step_Motor_Set_Speed_my(0,0);
			//my_printf(&huart5,"donw");
		}
	}
	
	else if(key_down==8)
	{
		PID_Start=0;
		Trig_Key4=!Trig_Key4;
		if(Trig_Key4)
		{
			Step_Motor_Set_Speed_my(0,-0.08);
			//my_printf(&huart5,"Run");
		}
		else
		{
			Step_Motor_Set_Speed_my(0,0);
			//my_printf(&huart5,"donw");
		}
	}

}
