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
 * @file icar.hpp
 * @author Leo (leo@saishukeji.com)
 * @brief 智能汽车控制（TOP）
 * @version 0.1
 * @date 2025-05-12
 *
 * @copyright Copyright (c) 2025
 *
 */

#include "fsm/busy.hpp"
#include "fsm/curve.hpp"
#include "fsm/fine.hpp"
#include "fsm/fork.hpp"
#include "fsm/park.hpp"
#include "fsm/slow.hpp"
#include "fsm/stop.hpp"
#include "fsm/cross.hpp"
// #include "com/client.hpp"
#include "com/uart.hpp"
#include "utils/detection.hpp"
#include "utils/show.hpp"
#include "utils/loop.hpp"
#include "ctrl/predeal.hpp"
#include "ctrl/center.hpp"
#include "ctrl/motion.hpp"

using namespace std;
using namespace cv;

bool curve_beep_done = false; // 是否已经发过蜂鸣器

class Icar
{
private:
    /**
     * @brief 状态机管理
     *
     */
    struct FsmFactory
    {
        shared_ptr<FsmBusy> busy;   // 避障控制
        shared_ptr<FsmPark> park;   // 停车场控制
        shared_ptr<FsmStop> stop;   // 停车区控制
        shared_ptr<FsmCross> cross; // 斑马线停车控制
        shared_ptr<FsmCurve> curve; // 连续弯道控制
        shared_ptr<FsmFine> fine;   // 禁行区控制
        shared_ptr<FsmFork> fork;   // 停车场岔路控制
        shared_ptr<FsmSlow> slow;   // 慢行区控制
    };

    FsmFactory fsmFactory;                // 状态机管理
    shared_ptr<Predeal> predeal;          // 图像预处理类
    shared_ptr<Show> show;                // 初始化UI显示窗口
    shared_ptr<cv::VideoCapture> capture; // Opencv相机类
    shared_ptr<Detection> detection;      // 目标检测类
    // shared_ptr<Client> client;            // TCP客户端通信类
    shared_ptr<Params> params;            // 车辆状态参数（FSM共享传递）
    shared_ptr<Loops> loops;              // 子线程循环
    shared_ptr<Center> center;            // 控制中心处理类
    shared_ptr<Motion> motion;            // 运动控制器
    shared_ptr<Uart> uart;                // 串口通信类

    // 全局共享数据链
    cv::Mat imgShare;
    std::mutex mtxImg;
    std::condition_variable cvImg;
    std::atomic<bool> readyImg{false};
    std::mutex mtxRes;
    std::atomic<bool> readyRes{false};


    /**
     * @brief AI 模型推理
     *
     */
    void runModel()
    {
        std::unique_lock<std::mutex> lock(mtxImg);
        cvImg.wait(lock, [this]
                   { return readyImg.load(); });
        cv::Mat img = imgShare.clone(); // 图像拷贝出来再释放锁
        readyImg = false;
        lock.unlock();

        // 启动AI推理
        detection->inference(img);
        std::lock_guard<std::mutex> lock_result(mtxRes);
        params->results = detection->results;
        readyRes = true;
    }

    /**
     * @brief 有限状态机任务执行
     *
     */
    void runFsm(Mat &img,cv::Mat img_my)
    {
        if (params->mode == FsmMode::FORK ||
            params->mode == FsmMode::SLOW) // 状态复位
            params->mode = FsmMode::NORMAL;
        fsmFactory.stop->run(img); // 停车区识别与规划
        //params->mode = fsmFactory.stop->getMode();
        if(params->mode != FsmMode::PARK && params->mode != FsmMode::STOP)
        {
            fsmFactory.cross->run(img); // 斑马线停车识别与规划
            params->mode = fsmFactory.cross->getMode();
        }
        if (params->mode == FsmMode::NORMAL || params->mode == FsmMode::PARK) // 停车场图像处理
        {
            fsmFactory.park->run(img);
            params->mode = fsmFactory.park->getMode();
            //if (mode != FsmMode::NORMAL)
                //params->mode = mode;
        }
        if (params->mode == FsmMode::NORMAL || params->mode == FsmMode::CURVE || params->mode == FsmMode::CROSS) // 连续弯道
        {
            fsmFactory.curve->run(img);
            params->mode = fsmFactory.curve->getMode();
        }
        if (params->mode == FsmMode::NORMAL && !enable_CONE && params->ctrl.slow == false) // 岔路识别与规划
        {
            fsmFactory.fork->run(img);
            params->mode = fsmFactory.fork->getMode();
        }

        fsmFactory.slow->run(img); // 慢行区识别与规划
        if (params->mode == FsmMode::NORMAL)
            params->mode = fsmFactory.slow->getMode();

        if(params->mode != FsmMode::PARK)
        {
            fsmFactory.busy->run(img_my); // 施工区识别与规划
            if ((params->mode == FsmMode::NORMAL || params->mode == FsmMode::CROSS)&&(params->mode != FsmMode::SLOW))
                params->mode = fsmFactory.busy->getMode();
        }      
        
        if(params->mode != FsmMode::PARK)
        {
            fsmFactory.fine->run(img); // 禁行区识别与规划 park fine
            if (params->mode == FsmMode::NORMAL)
                params->mode = fsmFactory.fine->getMode();
        }
  
        // if (params->mode != params->modeLast)
        // {
        //     uart->buzzerSound(uart->BUZZER_DING); // 提示音效
        //     params->modeLast = params->mode;
        // }
        // if (params->mode == FsmMode::CURVE)
        // {
        //     uart->buzzerSound(uart->BUZZER_DING); // 提示音效
        // }
        if (params->mode == FsmMode::CURVE)
        {
            if (!curve_beep_done) // 第一次识别到 CURVE
            {
                uart->buzzerSound(uart->BUZZER_DING); // 发一次蜂鸣器
                curve_beep_done = true;               // 标记已经发过
            }
        }
        else
        {
            curve_beep_done = false; // 离开 CURVE，重置标志
        }
    }

public:
    /**
     * @brief 参数初始化
     *
     */
    Icar()
    {
        params = make_shared<Params>();                        // 初始化参数
        center = make_shared<Center>();                        // 控制中心处理类
        motion = make_shared<Motion>();                        // 运动控制器
        predeal = make_shared<Predeal>(params->config.binary); // 图像预处理类
        detection = make_shared<Detection>(params->config.model,params->config.score); // AI模型初始化

        // // 初始化TCP通信客户端
        // client = make_shared<Client>();
        // if (!client->start())
        // {
        //     printf("[Error]: Socket init failed!!!\n");
        //     exit(-1);
        // }
        // client->buzzerSound(client->BUZZER_OK); // 提示音效

        //*******************************************<USB转串口初始化>*********************************************/
        uart = make_shared<Uart>("/dev/ttyUSB0"); // 初始化串口驱动
        int ret = uart->open();
        if (ret != 0)
        {
            printf("[Error] Uart Open failed!\n");
            // return -1;
        }
        uart->startReceive(); // 启动数据接收子线程
        //*******************************************<USB转串口初始化>*********************************************//

        //**************************************************< USB摄像头初始化 >*****************************************/
        std::cout << "0:run,  1:debug: ";
        cin >> params->config.debug;         //输入模式

         capture = make_shared<cv::VideoCapture>("/dev/video0"); // 打开摄像头
         if (!capture->isOpened())
         {
             printf("[Error]: Can not open video device!!!\n");
             exit(-1);
         }
        if (params->config.debug)
        {
            namedWindow("smartcar", WINDOW_AUTOSIZE);
        }
         //capture->set(cv::CAP_PROP_FOURCC, cv::VideoWriter::fourcc('M', 'J', 'P', 'G')); // 改变编码方式
         capture->set(cv::CAP_PROP_FRAME_WIDTH, COLSCAMERA);  // 设置图像分辨率
         capture->set(cv::CAP_PROP_FRAME_HEIGHT, ROWSCAMERA); // 设置图像分辨率
         capture->set(cv::CAP_PROP_FPS, 30);                  // 设置帧率
        //**************************************************< USB摄像头初始化 >****************************************************//

        // FSM有限状态机初始化
        fsmFactory.busy = make_shared<FsmBusy>(params);   // 避障控制实例化
        fsmFactory.park = make_shared<FsmPark>(params);   // 停车场控制实例化
        fsmFactory.stop = make_shared<FsmStop>(params);   // 斑马线停车控制实例化
        fsmFactory.cross = make_shared<FsmCross>(params); // 斑马线停车控制实例化
        fsmFactory.curve = make_shared<FsmCurve>(params); // 连续弯道控制实例化
        fsmFactory.fine = make_shared<FsmFine>(params);   // 禁行区控制实例化
        fsmFactory.fork = make_shared<FsmFork>(params);   // 停车场岔路控制实例化
        fsmFactory.slow = make_shared<FsmSlow>(params);   // 慢行区控制实例化

        // 启动AI推理子线程
        loops = make_shared<Loops>("LoopAI", 1.f / 30.f, std::bind(&Icar::runModel, this));
        loops->start(); // RL开始推理

        printf("[OK]: Params initial succeed!!!\n");

        //************************************< 延时发车 串口发送数据以设置停车和蜂鸣器 >*****************************************//
        if (!params->config.debug)
        {
            printf("--------------2s后发车!!!-------------------\n");
            uart->buzzerSound(uart->BUZZER_OK);
            while (ret < 10)
            {
                //uart->carControl(0, PWMSERVOMID); // 通信控制车辆停止运动 //舵机中值
                waitKey(200);
                ret++;
            }
            //uart->buzzerSound(uart->BUZZER_START); // 祖传提示音效
            printf("--------------发车!!!-------------------\n");
        }
        //************************************< 延时发车 串口发送数据以设置停车和蜂鸣器 >*****************************************//
    };
    ~Icar() {};

    /**
     * @brief 程序主循环
     *
     */
    void running()
    {
        //[01] 视频源读取
        cv::Mat img;

        if (!capture->read(img))
            return;


        //[03] 图像预处理
        cv::Mat imgBin;
        predeal->correction(img); // 图像矫正
        /*---------------子线程共享数据，避免浅拷贝-----------------*/
        std::lock_guard<std::mutex> lock(mtxImg);
        imgShare = img.clone();
        readyImg = true;
        cvImg.notify_one();
        /*-------------------------------------------------------*/
        imgBin = predeal->binaryzation(img); // 图像二值化

        //[04] 赛道识别
        bool is_curve;
        if (params->mode == FsmMode::CURVE)
        {
            is_curve = true;
        }
        else
        {
            is_curve = false;
        }
        params->track->handle(imgBin,is_curve);
        if (params->config.debug)
        {
            //show->setNewWindow(1, "Bin", imgBin);
            cv::Mat imgTrack = img.clone();
            params->track->drawImage(imgTrack); // 图像绘制赛道识别结果
            //show->setNewWindow(2, "Track", imgTrack);
            if (params->config.saveIpm && params->config.saveImg)
            {
                cv::Mat imgIpm;
                ipm.homography(imgTrack, imgIpm);
                savePicture(imgIpm); // 保存图像
            }
        }

        //[05] 有限状态机任务执行
        params->ctrl.fitting = false;
        runFsm(imgBin,img);

        //[06] 控制中心计算
        //*****************************************************< 车辆控制中心拟合 >*****************************************************//
        int calstartline = params->config.calstartline;
        if (params->mode == FsmMode::BUSY)
        {
            calstartline = params->config.people_cone_calstartline;
        }
        center->fitting(params,calstartline);
        //*****************************************************< 车辆控制中心拟合 >*****************************************************//

        //[07] 车辆运动控制  
        if (params->mode == FsmMode::NORMAL || params->mode == FsmMode::FORK || params->mode == FsmMode::CROSS )
        {
            params->config.turnP = motion->pl * motion->pure_angle * motion->pure_angle / 50 + motion->ph; //  设置P值为姿态参数乘以纯角度的平方除以50加上姿态参数的值
            // if(P>motion.params.pl*45*45/50 + motion.params.ph) P=motion.params.pl*45*45/50 + motion.params.ph;
            //偏角越大，P 值越大，小偏角时 P 值接近 ph，大偏角时 P 会增加，增加转向力度。
            if (params->config.turnP > 3) 
                params->config.turnP = 3;
            // params->config.turnD = params->config.Norm_D;
        }
        else if(params->mode == FsmMode::SLOW)
         { 
              params->config.turnP=params->config.Slow_P;
              params->config.turnD=params->config.Slow_D;
         }
         /*else if(params->mode == FsmMode::CURVE)
         {
            params->config.turnP = motion->pl * motion->pure_angle * motion->pure_angle / 50 + motion->ph; //  设置P值为姿态参数乘以纯角度的平方除以50加上姿态参数的值
            // if(P>motion.params.pl*45*45/50 + motion.params.ph) P=motion.params.pl*45*45/50 + motion.params.ph;
            //偏角越大，P 值越大，小偏角时 P 值接近 ph，大偏角时 P 会增加，增加转向力度。
         }*/
        //  else if(params->mode == FsmMode::BUSY)
        //   {
        //       params->config.turnP=params->config.Busy_P;
        //       params->config.turnD=params->config.Busy_D;
        //   }
        motion->poseControl(params);     
        motion->speedControl(params);
        
        //[08] 综合显示调试UI窗口
        if (params->config.debug)
        {
            detection->drawBox(img);        // 图像绘制AI结果
            center->drawImage(params, img); // 图像绘制控制路径
            motion->drawImage(params, img); // 图像绘制速度
            imshow("smartcar",img);//显示图像到电脑
            waitKey(20);
            //printf("角度：%d\n",params->ctrl.servo);
        }
        else // 实车控制
        {
                //[02] 图像存储
            if (params->config.saveImg && !params->config.debug) // 存储原始图像
            {
                detection->drawBox(img);        // 图像绘制AI结果
                center->drawImage(params, img); // 图像绘制控制路径
                motion->drawImage(params, img); // 图像绘制速度
                savePicture(img);
            }
            else if (params->config.saveImg && params->config.debug) // 存储调式图像
                show->save = true;
            //printf("速度：%f\n",params->ctrl.speed);
            uart->carControl(params->ctrl.speed, params->ctrl.servo); // 串口通信控制车辆
        }
    }
};
