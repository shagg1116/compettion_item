#include "my_uart.h"

struct rt_ringbuffer ringbuffer_pi;


uint8_t ringbuffer_pool_pi[128];


uint8_t output_buffer_pi[128];
uint8_t need_change_direction,Find_Flag;

uint16_t light_x,light_y,center_x,center_y;
//$$[命令类型],[参数1],[参数2]##
void process_uart_command(void) 
{
    char* buffer = (char*)output_buffer_pi;
    char* saveptr;
    char* token = strtok_r(buffer, "\r\n", &saveptr); // 按行分割
    
    while(token != NULL)
    {
        // 检查消息起始和结束标记
        if(strncmp(token, "$$", 2) == 0 && strstr(token, "##") != NULL)
        {
            // 跳过前导的"$$"
            char* cmd_start = token + 2;
            // 找到命令结束位置
            char* cmd_end = strstr(cmd_start, "##");
            
            if(cmd_end != NULL)
            {
                *cmd_end = '\0'; // 截断命令部分
                
                // 检查是否是坐标命令（包含逗号）
                char* comma_pos = strchr(cmd_start, ',');
                if(comma_pos != NULL)
                {
                    // 这是坐标命令（center或light）
                    *comma_pos = '\0'; // 分隔命令类型和参数
                    char* cmd_type = cmd_start;
                    
                    char* x_str = comma_pos + 1;
                    char* y_str = strchr(x_str, ',');
                    
                    if(y_str != NULL)
                    {
                        *y_str = '\0'; // 分隔x和y
                        y_str++;       // 移动到y值开始位置
                        
                        int x = atoi(x_str);
                        int y = atoi(y_str);
                        
                        if(strcmp(cmd_type, "light") == 0)
                        {
                            light_x = x;
                            light_y = y;
                        }
                        else if(strcmp(cmd_type, "center") == 0)
                        {
                            center_x = x;
                            center_y = y;
													if(center_x!=0)
														need_change_direction=0;					//识别不到发送0坐标，把0坐标过滤
													Run_Mode=1;											//但是识别错了一次，发的就不是0了，所以在K230中每次发送坐标前识别前清零
                        }								//这样识别不到时会发送0坐标，当是0坐标的时候，PID不运算
                    }
                }
                else
                {
                    // 这是无矩形指令
                    if(strcmp(cmd_start, "no_rect") == 0)
                    {
                        // 设置标志位或直接调用电机控制函数
											
                        need_change_direction = 1; // 全局变量标志
                        // 或者直接调用电机控制函数
                        // motor_change_direction();
                    }
												
                }
            }
        }
        token = strtok_r(NULL, "\r\n", &saveptr);
    }
    memset(output_buffer_pi, 0, sizeof(output_buffer_pi));
}
//void process_uart_command(void) 
//{
//    char* buffer = (char*)output_buffer_pi;
//    char* saveptr;
//    char* token = strtok_r(buffer, "\r\n", &saveptr); // 按行分割
//    
//    while(token != NULL)
//    {
//        // 检查消息起始和结束标记
//        if(strncmp(token, "$$", 2) == 0 && strstr(token, "##") != NULL)
//        {
//            // 跳过前导的"$$"
//            char* cmd_start = token + 2;
//            // 找到命令结束位置(第一个逗号前)
//            char* first_comma = strchr(cmd_start, ',');
//            
//            if(first_comma != NULL)
//            {
//                // 提取命令类型
//                char cmd_type[10] = {0};
//                strncpy(cmd_type, cmd_start, first_comma - cmd_start);
//                
//                char* x_str = first_comma + 1;
//                char* y_str = strchr(x_str, ',');
//                
//                if(y_str != NULL)
//                {
//                    *y_str = '\0'; // 分隔x和y
//                    y_str++;       // 移动到y值开始位置
//                    
//                    // 检查y值后面是否有"##"
//                    char* end_marker = strstr(y_str, "##");
//                    if(end_marker != NULL)
//                    {
//                        *end_marker = '\0'; // 截断y值
//                        
//                        int x = atoi(x_str);
//                        int y = atoi(y_str);
//                        
//                        if(strcmp(cmd_type, "light") == 0)
//                        {
//                            light_x = x;
//                            light_y = y;
//                        }
//                        else if(strcmp(cmd_type, "center") == 0)
//                        {
//                            center_x = x;
//                            center_y = y;
//                        }
//                    }
//                }
//            }
//        }
//        token = strtok_r(NULL, "\r\n", &saveptr);
//    }
//    memset(output_buffer_pi, 0, sizeof(output_buffer_pi));
//}

void uart_proc()
{
	uint16_t length_pi;
	length_pi = rt_ringbuffer_data_len(&ringbuffer_pi);
	if(length_pi > 0)
	{
		rt_ringbuffer_get(&ringbuffer_pi, output_buffer_pi, length_pi);  // //output_buffer_pi	：目标缓冲区，用来存放取出的数据。
		//output_buffer_pi[length_pi] = '\0'; // 确保字符串终止
	}
}
