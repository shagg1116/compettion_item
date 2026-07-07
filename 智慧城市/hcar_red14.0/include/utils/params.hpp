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
 * @file state.hpp
 * @author Leo (leo@saishukeji.com)
 * @brief 机器人状态信息
 * @version 0.1
 * @date 2025-04-08
 *
 * @copyright Copyright (c) 2025
 *
 */

#include <string>
#include <iostream>
#include <unistd.h>
#include <cmath>
#include <fstream>
#include "utils/json.hpp"
#include "ctrl/track.hpp"

using namespace std;

/**
 * @brief FSM状态场景
 *
 */
enum class FsmMode
{
    NORMAL, // 基础赛道
    FORK,   // 岔路
    PARK,   // 停车场
    BUSY,   // 施工障碍
    SLOW,   // 慢行区
    CURVE,  // 连续弯道
    FINE,   // 禁行区
    STOP,   // 停车区
    CROSS,  // 斑马线
};

/**
 * @brief 车辆控制指令
 *
 */
struct Control
{
    bool stop = false;            // 车辆停止运动
    bool back = false;            // 倒车
    bool slow = false;            // 车辆减速
    uint16_t servo = PWMSERVOMID; // 发送给舵机的PWM
    float speed = 0.0;            // 发送给电机的速度
    int center = COLSIMAGE / 2;   // 控制中心
    vector<PointX> centerEdge;    // 赛道中心点集
    int lineArea = 0;             // 面积规划行序号
    bool fitting = false;         // 控制中心拟合标志(停车场专用)
    bool parking = false;         // 停车场特殊模式
    int countAcc = 500;           // 缓加速计数器
    int aim_idx=0;
    int speed_aim_idx=0; 
    float Curve_threshold=0;
};
/**
 * @brief 控制器核心参数
 *
 */
struct Config
{
    float velLow = 1.0;                                 // 智能车最低速:m/s
    float velHigh = 1.0;                                // 智能车最高速:m/s
    float velSlow = 1.0;                                // 慢性区速度:m/s
    float velPark = 1.0;                                // 充电站车速
    float velCurve = 1.0;                               // 连续弯道速度:m/s
    float velNormal = 1.0;                                //正常路段速度：m/s
    float velBusy = 1.0;                                // 施工区速度:m/s
    float velStop = 1.0;                                // 停车区速度: m/s
    float velCross = 1.0;                               // 斑马线速度: m/s
    float runP1 = 1.5;                                  // 比例系数：直线控制量
    float runP2 = 0.012;                                // 动态P变化系数
    float turnP = 3.5;                                  // 比例系数：转弯控制量
    float turnD = 3.5;                                  // 微分系数：转弯控制量
    bool debug = false;                                 // 调试模式使能
    bool saveImg = false;                               // 存图使能
    bool saveIpm = false;                               // 存储IPM图像
    uint16_t rowCutUp = 10;                             // 图像顶部切行
    uint16_t rowCutBottom = 10;                         // 图像底部切行
    bool fork = true;                                   // 岔路使能
    bool fine = true;                                   // 禁行区使能
    bool park = true;                                   // 停车场使能
    bool spot = true;                                   // 停车位使能
    bool curve = true;                                  // 连续弯道使能
    bool busy = true;                                   // 施工区使能
    bool slow = true;                                   // 慢行区使能
    bool stop = true;                                   // 停车区使能
    bool cross = true;                                  // 斑马线停车使能
    float overlap = 0.3;                                // 智能车与车道线重合度(%)
    float score = 0.5;                                  // AI检测置信度
    int binary = -1;                                    // 图像二值化阈值
    int halfroad=1;                                     //道路半宽
    float Norm_P = 1.0;                                 // 直道P
    float Norm_D = 1.0;                                 // 直道D
    float Danger_P = 1.0;                               //危险区P（行人）
    float Danger_D = 1.0;                               //危险区D（行人）
    float Curve_P = 1.0;                                // 连续弯道P
    float Curve_D = 1.0;                                // 连续弯道D
    float Busy_P = 1.0;                                 // 施工区P
    float Busy_D = 1.0;                                 // 施工区D
    float Slow_P = 1.0;                                 // 减速区P
    float Slow_D = 1.0;                                 // 减速区D
    float aim_distance = 0.6;
    float using_resample_dist = 0.05;
    int calstartline=100;
    int people_cone_calstartline=110;
    int park_lost_counter=1;
    int enter_ku_timeout=1;
    float out_turn_left_ratio=1.0;
    int pre_out_turn_left_time=1;
    int out_turn_left_time=1;
    int curve_slow_time=1;
    float cross_enable_ratio=1.0;
    float cross_stop_ratio=1.0;
    int cross_stop_time=1;
    int stop_counter=0;
    int turn_left_time=0;
    int enter_ku_turn_time=0;
    int down_fork_count=0;
    float up_fork_ratio=1.0;
    float down_fork_ratio=1.0;
    float forkin_ratio =1.0;
    float up_weight_curve = 1.0;
    float down_weight_curve = 1.0;
    float up_weight_busy = 1.0;
    float down_weight_busy = 1.0;

    int people_right = 0;
    int people_left = 0;

    float people_ratio =1.0;

    float people_vel = 1.0;
    


 
    string model = "../res/models/yolov3_mobilenet_v1"; // 模型路径
    string video = "../res/samples/sample.mp4";         // 视频路径
    NLOHMANN_DEFINE_TYPE_INTRUSIVE(Config,
        velLow, velHigh, velSlow, velPark, velCurve, velBusy, velStop, velCross, velNormal,
        runP1, runP2, turnP, turnD, debug, saveImg, saveIpm, rowCutUp, rowCutBottom,
        fork, fine, park, spot, curve, busy, slow, stop, cross,
        overlap, score, binary, model, video, halfroad, Norm_P, Norm_D, Danger_P,
        Danger_D, Curve_P, Curve_D, Busy_P, Busy_D, Slow_P, Slow_D, aim_distance, using_resample_dist, calstartline, people_cone_calstartline,
        park_lost_counter, enter_ku_timeout, out_turn_left_ratio, pre_out_turn_left_time, out_turn_left_time, curve_slow_time, cross_enable_ratio,
        cross_stop_ratio, cross_stop_time, stop_counter, turn_left_time, enter_ku_turn_time, down_fork_count, up_fork_ratio, down_fork_ratio,
        forkin_ratio,up_weight_curve,down_weight_curve,up_weight_busy,down_weight_busy,people_right,people_left,people_ratio,people_vel
    );
};

/**
 * @brief 车辆状态参数（FSM共享传递）
 *
 */
struct Params
{
public:
    /**
     * @brief Construct a new Params object
     *
     */
    Params()
    {
        // 加载本地json配置文件
        string path = "../res/config.json";
        std::ifstream fileStr(path);
        if (!fileStr.good())
        {
            std::cout << "Error: Params file path:[" << path << "] not find !!!" << std::endl;
            exit(-1);
        }
        nlohmann::json configs;
        fileStr >> configs;
        try
        {
            config = configs.get<Config>();
        }
        catch (const nlohmann::detail::exception &e)
        {
            std::cerr << "Json Params Parse failed :" << e.what() << std::endl;
            exit(-1);
        }

        mode = FsmMode::NORMAL;                    // 初始化控制模式
        modeLast = FsmMode::NORMAL;                // 初始化控制模式
        track = make_shared<Track>();              // 赛道线处理
        track->rowCutUp = config.rowCutUp;         // 图像顶部切行（前瞻距离）
        track->rowCutBottom = config.rowCutBottom; // 图像底部切行（盲区距离）
    };
    ~Params() {};

    Control ctrl;                       // 车辆控制指令(实时)
    Config config;                      // 系统配置
    FsmMode mode, modeLast;             // FSM状态场景
    shared_ptr<Track> track;            // 赛道识别类
    std::vector<PredictResult> results; // AI推理结果
private:
};