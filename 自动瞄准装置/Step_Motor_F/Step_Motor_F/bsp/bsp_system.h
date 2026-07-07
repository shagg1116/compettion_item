#ifndef __BSP_SYSTEM_H__
#define __BSP_SYSTEM_H__

#include "RTE_Components.h"             // Component selection


#include <stdarg.h>
#include <string.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>
#include <math.h>
#include <ctype.h>
#include "I2C.h"
#include "PID.h"
#include "usart.h"
#include "Key.h"
#include "my_uart.h"
#include "schedule.h"
#include "ringbuffer.h"
#include "driver_oled.h"
#include "step_motor_bsp.h"
#include "Emm_V5.h"


extern struct rt_ringbuffer ringbuffer_pi;


extern uint8_t pi_rx_buf[128];


extern uint8_t ringbuffer_pool_pi[128];
#endif
