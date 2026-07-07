#include "MyPID.h"

PID_T pid_x;//步进电机
PID_T pid_y;

//void pid_init(PID_T * _tpPID, float _kp, float _ki, float _kd, float _target, float _limit)
void PID_INIT(void)
{
	/********************pid参数************************/													     
	pid_init(&pid_x , 3, 1, 0.02, 0, 0); 	//
	pid_init(&pid_y , 3, 1, 0.02, 0, 0); 	//

}

float pid_calc(PID_T *pid, float current, float target)
{
	pid->current = current;
	pid->target = target;
	pid->error = target - current;
}