#pragma once
/**
 ********************************************************************************************************
 *                                               示例代码
 *                                             EXAMPLE  CODE
 *
 *                      (c) Copyright 2024; SaiShu.Lcc.; Leo; https://bjsstech.com
 *                                   版权所属[SASU-北京赛曙科技有限公司]
 *
 *            The code is for internal use only, not for commercial transactions(开源学习).
 *            The code ADAPTS the corresponding hardware circuit board(智能汽车-ICAR),
 *            The specific details consult the professional(欢迎联系我们,代码持续更正，敬请关注相关开源渠道).
 *********************************************************************************************************
 * @file motion.hpp
 * @author Leo (leo@saishukeji.com)
 * @brief 运动控制器
 * @version 0.1
 * @date 2025-07-14
 *
 * @copyright Copyright (c) 2025
 *
 */

#include <cmath>
#include <numeric>
#include "utils/tools.hpp"
#include "utils/params.hpp"
#include "fsm/park.hpp"
#include "fsm/cross.hpp"
#include "fsm/slow.hpp"

#define PI 3.141593
#define pixel_per_meter 189

using namespace std;

class Motion
{

public:        
    float pure_angle= 0;        // 表示车辆当前的姿态角度，用于计算车辆的转向角度。//保存上一次的姿态角度，用于计算角度变化率（导数）。
    float pl = 0.01;
    float ph = 4; // 这个是啥//icar.cpp中465行和453行p值的计算有用到，ai说是调整p值的基准水平，ph 的作用是确保即使在 pure_angle 很小时，P 值也不会过小，从而保证控制器的稳定性和响应速度。
    int curve_slowcount  = 0;   //我加的计数减速标志位 
    int curve_cross_speedcount = 0;
    int person_speed_count = 0;
    int curve_lost = 0;
    int ctrl_center_last = 160;
    int ctrl_center_last_last = 160;
    int cross_slow_first_flag = true;
    /**
     * @brief 姿态PD控制器
     *
     * @param center 智能车控制中心
     */
    void poseControl(shared_ptr<Params> &params)
    {
        
        if(params->mode == FsmMode::CURVE)
        {
            if(abs(params->ctrl.center - ctrl_center_last)>100 && curve_lost < 5)
            {
                curve_lost++;
                if((ctrl_center_last - ctrl_center_last_last) >= 0)
                {
                    params->ctrl.center = ctrl_center_last + 3;
                }
                else
                {
                    params->ctrl.center = ctrl_center_last - 3;
                }
                printf("丢失\n");
            }
            else
            {
                curve_lost = 0;
            }
        }
        float error; // 图像控制中心转换偏差
        if(params->mode == FsmMode::SLOW)
        {
            error = params->ctrl.center + 20 - COLSIMAGE / 2;
        }
        else if(params->mode == FsmMode::BUSY)
        {
            error = params->ctrl.center  - COLSIMAGE / 2;
        }
        else if(params->mode == FsmMode::CURVE)
        {
            if(params->ctrl.speed == 0.8)
            {
                error = params->ctrl.center + 10 - COLSIMAGE / 2;
            }
            else
            {
                error = params->ctrl.center  + 10 - COLSIMAGE / 2;
            }
        }
        else if(park_enable_flag)
        {
            error = params->ctrl.center - 10 - COLSIMAGE / 2;
        }
        else if(park_forwork_flag)
        {
            error = params->ctrl.center + 10 - COLSIMAGE / 2;
        }
        else
        {
            error = params->ctrl.center - COLSIMAGE / 2;
        }
        ctrl_center_last_last = ctrl_center_last;
        ctrl_center_last = params->ctrl.center;
        static int errorLast = 0;                          // 记录前一次的偏差
        static float pure_angleLast = 0; 
        if (abs(error - errorLast) > COLSIMAGE / 20)
        {
            error = error > errorLast ? errorLast + COLSIMAGE / 10
                                      : errorLast - COLSIMAGE / 10;
        }
        if (params->mode == FsmMode::NORMAL || params->mode == FsmMode::FORK)
        {
            // 纯跟随
            PointX car(ROWSIMAGE - 1, COLSIMAGE / 2 - 1);    //车辆在图像坐标系中的位置
            // 计算远锚点偏差值 delta
            float dy = params->ctrl.centerEdge[params->ctrl.aim_idx].x - car.x;
            float dx = car.y - params->ctrl.centerEdge[params->ctrl.aim_idx].y;
            float dn = sqrt(dx * dx + dy * dy);                                                      // 求平方根
            pure_angle = atanf(pixel_per_meter * 2 * params->config.aim_distance  * dx / dn / dn) / PI * 180; // atanf返回反正切值 计算车辆为了追踪远锚点需要转动的角度
            int pwmDiff1 = 0;
            pwmDiff1 = (-pure_angle * params->config.turnP) + (pure_angle - pure_angleLast) * (-params->config.turnD); // 舵机PWM偏移量
            pure_angleLast = pure_angle; 
            params->ctrl.servo = (uint16_t)(PWMSERVOMID + pwmDiff1 + 20); // PWM转换
            if (params->ctrl.servo > PWMSERVOMAX)
                params->ctrl.servo = PWMSERVOMAX;
            else if (params->ctrl.servo < PWMSERVOMIN)
                params->ctrl.servo = PWMSERVOMIN;
        }
        else
        {
            if(params->mode == FsmMode::PARK)
            {
                params->config.turnP = abs(error) * params->config.runP2 + params->config.runP1;
            }
             else if(params->mode == FsmMode::BUSY)
            {
                params->config.turnP=params->config.Busy_P;
                params->config.turnD=params->config.Busy_D;
            }
            else if(params->mode == FsmMode::CURVE)
            {
                //params->config.runP2   2.5
                params->config.turnP = abs(error) * params->config.runP2 + params->config.Curve_P;
                //printf("p:%f\n",params->config.turnP );
                //params->config.turnP=params->config.Curve_P;
                params->config.turnD=params->config.Curve_D;
            }
            else
            {
                params->config.turnP = abs(error) * params->config.runP2 + params->config.runP1;
            }
            //params->config.turnP = abs(error) * params->config.runP2 + params->config.runP1;
            int pwmDiff = (error * params->config.turnP) + (error - errorLast) * params->config.turnD;
            errorLast = error;
            params->ctrl.servo = (uint16_t)(PWMSERVOMID + pwmDiff + 20); // PWM转换
            if (params->ctrl.servo > PWMSERVOMAX)
                params->ctrl.servo = PWMSERVOMAX;
            else if (params->ctrl.servo < PWMSERVOMIN)
                params->ctrl.servo = PWMSERVOMIN;

                //printf("中心点控制\n");
        }

        
    }

    /**
     * @brief 变加速控制
     *
     * @param params
     */
    void speedControl(shared_ptr<Params> &params)
    {
        if(params->mode != FsmMode::CURVE && curve_slowcount != 0)//弯道计数复位
        {
            curve_slowcount = 0;
            //printf("弯道计数复位\n");
        }
        if (params->ctrl.stop) // 停车
        {
            params->ctrl.speed = 0.0;
            return;
        }
        if(curve_cross_slow)
        {
            curve_cross_speedcount++;
            if(curve_cross_speedcount > 15)
            {
                curve_cross_speedcount = 0;
                curve_cross_slow = false;
            }
            params->ctrl.speed = 0.8;
            return;
        }
        if(slow_cross_speed_flag)
        {
            curve_cross_speedcount++;
            if(curve_cross_speedcount > 15)
            {
                curve_cross_speedcount = 0;
                slow_cross_speed_flag = false;
            }
            params->ctrl.speed = params->config.velCross;
            return;
        }
        if(is_person && params->mode != FsmMode::SLOW)
        {
            person_speed_count++;
            if(person_speed_count>=5)
            {
                is_person = false;
                person_speed_count = 0;
            }
            params->ctrl.speed = params->config.people_vel;
            return;
        }
        if (params->ctrl.back) // 倒车(停车场)
        {
            params->ctrl.speed = -0.8;
            return;
        }
    

        if (params->mode == FsmMode::STOP) // 停车区速度
        {
            params->ctrl.speed = params->config.velStop;
           
            return;
        }
        else if (params->mode == FsmMode::PARK) // 停车场速度
        {
            if(guadual_go_flag)
            {
                params->ctrl.speed = 0.2;
            }
            else if(turn_left_flag)
            {
                params->ctrl.speed = 0.8;
            }
            else if(exit_ku_flag)
            {
                params->ctrl.speed = 1.0;
            }
            else
            {
                params->ctrl.speed = params->ctrl.speed = params->config.velPark;
            }

            return;
        }
        else if (params->mode == FsmMode::CROSS) // 斑马线速度
        {
            params->ctrl.speed = params->config.velCross;
            return;
        }
        else if (params->mode == FsmMode::BUSY) // 施工区速度
        {
            params->ctrl.speed = params->config.velBusy;
            //printf("施工区\n");
            return;
        }
        else if (params->mode == FsmMode::CURVE) // 连续弯道速度
        {
            cross_slow_first_flag = true;
            not_stop = false;
            curve_slowcount++;
            //printf("curve_slowcount%d\n",curve_slowcount);
            if(curve_slowcount > params->config.curve_slow_time)//1.8是50
            {
                //printf("到达计数点\n");
                params->ctrl.speed = 0.8;
            }
            else
            {
                params->ctrl.speed = params->config.velCurve;
            }
            //printf("连续弯道\n");
            return;
        }
        else if (params->mode == FsmMode::FORK) // 岔道速度
        {
            params->ctrl.speed = params->config.velNormal;
            //printf("T路口\n");
            return;
        }
        else if (params->mode == FsmMode::NORMAL) // 普通速度
        {
            params->ctrl.speed = params->config.velNormal;
            //printf("普通路段\n");
            return;
        }
        else if (params->mode == FsmMode::SLOW)             // 减速区速度
        {
            if(params->ctrl.slow == false)
            {
                params->ctrl.speed = 1.0;
                return;
            }
            if(cross_slow_first_flag)
            {
                cross_slow_stop = true;
                cross_slow_first_flag = false;
            }
            params->ctrl.speed = params->config.velSlow;
            //printf("减速区\n");
            return;
        }
        else if (params->ctrl.countAcc < 50)        //用来在车辆从静止或低速启动时 逐步增加速度，避免瞬间加速过快
        {
            params->ctrl.countAcc++;
            params->ctrl.speed = params->config.velCross;
            return;
        }

        if (params->ctrl.speed > params->config.velHigh)
            params->ctrl.speed = params->config.velHigh;
    }

    /**
     * @brief 显示赛道线识别结果
     *
     * @param img 需要叠加显示的图像
     */
    void drawImage(shared_ptr<Params> &params, Mat &img)
    {
        std::string str = "Vel: " + doble2String(params->ctrl.speed, 2);
        putText(img, str, Point(COLSIMAGE - 100, 120), FONT_HERSHEY_PLAIN, 1, Scalar(0, 0, 255), 1); // 速度
        std::string str_servo = "Vel: " + doble2String(params->ctrl.servo, 2);
        putText(img, str_servo, Point(COLSIMAGE - 100, 140), FONT_HERSHEY_PLAIN, 1, Scalar(0, 0, 255), 1); // 速度
    }

    /**
     * @brief 车辆冲出赛道检测（保护车辆）
     *
     * @param track
     * @return true
     * @return false
     */
    void outlineCheck(shared_ptr<Params> &params)
    {
        if (outline) // 已出现
        {
            params->ctrl.stop = true; // 停车
            countRes++;
            if (countRes > 15)
            {
                std::cout << "-----> [Stop] Game over, system exit!!! <-----" << std::endl;
                std::exit(0); // 程序退出
            }
        }
        else // 出线检测
        {
            if (params->track->pointsEdgeLeft.size() < 30 &&
                params->track->pointsEdgeRight.size() < 30) // 防止车辆冲出赛道
            {
                countRes++;
                countOut = 0;
                if (countRes > 10)
                    outline = true;
            }
            else
            {
                countOut++;
                if (countOut > 30)
                {
                    countRes = 0;
                    countOut = 30;
                }
            }
        }
    }

private:
    int countRes = 0;
    int countOut = 0;
    bool outline = false; // 出线标志
};
