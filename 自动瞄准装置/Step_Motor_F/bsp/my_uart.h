#ifndef __my_uart_H__
#define __my_uart_H__

#include "bsp_system.h"


extern uint16_t light_x,light_y,center_x,center_y;
void process_uart_command(void) ;
void uart_proc(void);

extern uint8_t output_buffer_pi[128];

extern uint8_t need_change_direction;
#endif


