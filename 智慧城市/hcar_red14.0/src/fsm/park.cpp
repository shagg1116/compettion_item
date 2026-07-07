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
 * @file park.cpp
 * @author Leo (leo@saishukeji.com)
 * @brief 停车场控制
 * @version 0.1
 * @date 2025-05-12
 *
 * @copyright Copyright (c) 2025
 *
 */

 #include "fsm/park.hpp"
 #include "fsm/cross.hpp"
 bool inpark_falg = false;
 bool outpark_falg = false;
 bool turn_left_flag=false;
 bool exit_ku_flag=false;
 bool second_daoza_flag=false;
 bool park_forwork_flag = false;
 bool park_enable_flag = false;
 bool guadual_go_flag = false;
 bool not_stop = false;
 bool fine_flag = false;
 int TRACKOUT_time = 0;
 int TRACKOUT_countRes = 0;
 int fokin_count=0;
 int fokin_time=0;
 int stop_time=0;
 int timeout1=0;
 int timeout2=0;
 int timeout3=0;

 /**
  * @brief Construct a new Fsm Park
  *
  * @param par
  */
 FsmPark::FsmPark(std::shared_ptr<Params> par)
     : FSMState(FsmMode::PARK, par)
 {
 }
 
 /**
  * @brief Destroy the Fsm Park
  *
  */
 FsmPark::~FsmPark()
 {
 }
 
 /**
  * @brief 检查状态切换
  *
  * @return FsmMode 切换后的状态
  */
 FsmMode FsmPark::getMode()
 {
     if (step == Step::NONE || !params->config.park)
     {
         params->ctrl.parking = false;
         if(params->mode == FsmMode::CROSS)
         {
             return FsmMode::CROSS;
         }
         else
         {
             return FsmMode::NORMAL;
         }
     }
     else
     {
         params->ctrl.parking = true;
         return FsmMode::PARK;
     }
 }
 
 /**
  * @brief 运行FSM状态（循环主程序）
  *
  */
 void FsmPark::run(Mat &img)
 {
     if (!params->config.park) // 该模式未启用
         return;
 
     stopping = false; // 停车等待标志
     speedUp++;
     if (speedUp > 1000) // 出库缓加速计时
         speedUp = 1000;
 
     if (params->ctrl.stop || waiting) // 禁行区不进行车库图像处理
     {
         if (params->ctrl.stop)
         {
             if (step == Step::ENABLE || step == Step::FORKIN)
             {
                 stopping = true; // 停车等待标志
                 for (int i = 0; i < params->results.size(); i++)
                 {
                     if (params->results[i].type == LABEL_ICAR && (params->results[i].y + params->results[i].height) > ROWSIMAGE * 0.4) // AI标志：停车场
                     {
                         countWait++;
                         if (countWait > 2)
                         {
                             waiting = true;
                             countWait = 0;
                         }
                     }
                 }
             }
         }
         else if (waiting) // 等待前车入库
         {
             stopping = true; // 停车等待标志
             countWait++;
             if (countWait > 140) // 50ms * 140 = 7s
             {
                 waiting = false;
                 countWait = 0;
             }
         }
     }
 
     switch (step)
     {
     case Step::NONE: // AI未识别
     {

         for (int i = 0; i < params->results.size(); i++)
         {
             if (params->results[i].type == LABEL_PARK &&  
                 params->results[i].height < 130 && params->results[i].width < 110 &&
                 params->results[i].x > COLSIMAGE / 2) // AI标志：停车场
                {
                     countRes++;
                }            
         }
 
         if (countRes >= 3)
         {
            park_forwork_flag = true;
            setStep(Step::ENABLE); // 设置停车场新步骤
         }

 
         if (countRes > 0) // 识别AI标志后开始场次计数
         {
             countSes++;
             if (countSes >= 5)
             {
                 countSes = 0;
                 countRes = 0;
             }
         }
         break;
     }
 
     case Step::ENABLE: // 停车场使能
     {
         //countSes++;
        //  if (!params->ctrl.stop) // 停车等待
        //      timeout++;
        //  if (timeout > 80) // 超时退出停车状态
        //      reset();      // 停车场数据复位
 
         // 检测入库AI标志
         for (int i = 0; i < params->results.size(); i++)
         {
             if (params->results[i].type == LABEL_CHOICE &&  
                (params->results[i].y + params->results[i].height) >  ROWSIMAGE * params->config.forkin_ratio) // AI标志：左转直行
             {
                timeout++;
                if(timeout< 8)
                {
                    params->ctrl.stop = true;
                }
                else
                {
                    params->ctrl.stop = false;
                    park_forwork_flag = false;
                    setStep(Step::FORKIN); // 设置停车场新步骤
                    turn_left_flag= true;
                    printf("开始左转\n");
                    inpark_falg = true;  
                }
                break;
             }
         }
 
         // 检索绿灯，退出停车动作
         if (findSymbols(params->results, LABEL_FLOW)) // 搜索AI标志：绿灯
             countFlow++;                              // 直行计数器
         if (countFlow > 5)
             setStep(Step::NONE); // 退出停车
 
         break;
     }
 
     case Step::FORKIN: // 入库岔路转向
     {
         timeout++;
         replanTracking();                             // 车道线重绘（岔路左转）

        //  if(fokin_time>params->config.turn_left_time)
        //  {
        //      params->ctrl.stop = true;
        //      stop_time++;
        //      if(stop_time>20)
        //      {
        //          stop_time=0;
        //          setStep(Step::TRACKIN); // 设置停车场新步骤
        //          params->ctrl.stop = false;
        //      }
 
         //}
        //  for (int i = 0; i < params->results.size(); i++)
        //  {
        //      if (params->results[i].type == LABEL_GATE && (params->results[i].y + params->results[i].height) > ROWSIMAGE * params->config.down_fork_ratio) //
        //      {
        //          countRes++;
        //          break;
        //      }
        //  }
         //if (findSymbols(params->results, LABEL_GATE)) // 搜索AI标志：道闸
             // countRes++;
         if (timeout > params->config.turn_left_time) // 转向超时：
         {
             //printf("停止转向countRes%d timeout%d\n",countRes,timeout);
             spots.reset(); // 车位信息复位
             countOut = 0;
            
            params->ctrl.stop = false;

            setStep(Step::TRACKIN);

         }
 
         break;
     }
 
     case Step::TRACKIN: // 入库巡线中
     {
        park_enable_flag = true;
         timeout++;  // 超时计数
         countSes++; // 图像场次计数
         timeout1++;
         if(timeout1 < 45)
         {
            turn_left_flag= false;
            guadual_go_flag =true;
         }

         else
         {
            guadual_go_flag  =false;
         }
 
         //[01] 道闸检测
        //  for (int i = 0; i < params->results.size(); i++)
        //  {
        //      if (params->results[i].type == LABEL_GATE &&
        //          params->results[i].width > 100 &&
        //          params->results[i].height < 130) // 搜索AI标志：岔路箭头
        //      {
        //          if ((params->results[i].y + params->results[i].height) > ROWSIMAGE * 0.4) // 停车距离计算
        //          {
        //              stopping = true; // 停车等待标志
        //              break;
        //          }
 
        //          // 出停车场检测
        //         //  if ((params->results[i].y + params->results[i].height) > ROWSIMAGE * 0.6 && spots.checked) // 道闸距离估算
        //         //  {
        //         //      //printf("有意思\n");
        //         //      countOut++;
        //         //      if (countOut > 4)
        //         //          setStep(Step::TRACKOUT); // 设置停车场新步骤
 
        //         //      break;
        //         //  }
        //          timeout = 0; // 超时计数
        //          countRes = 0;
        //      }
        //  }
 
         //[02] 控制中心重规划
         spots.forks = findParkStation(params->results); // 搜索停车位坐标
         if (spots.forks.size() > 0)
         {

            PredictResult direction;
            direction = spots.forks[0];
 
             PointX start = PointX(ROWSIMAGE - 20, COLSIMAGE / 2 + 30); // 补线起点：车头
             if (countIn < 50)                                     // 起点矫正
             {
                 if (params->track->pointsEdgeLeft.size() > ROWSIMAGE / 5 && params->track->pointsEdgeRight.size() > ROWSIMAGE / 5)
                 {
                     start = {(params->track->pointsEdgeLeft[0].x + params->track->pointsEdgeRight[0].x) / 2,
                              (params->track->pointsEdgeLeft[0].y + params->track->pointsEdgeRight[0].y) / 2};
                     printf("触发另一个拟线\n");
                 }
                 countIn++;
             }
             PointX end = PointX(direction.y, direction.x + direction.width / 2 + 30); // 补线终点：AI标志
             end.y = end.y -20;
             PointX mid = PointX((start.x + end.x) / 2, (start.y + end.y) / 2);   // 补线中点
             vector<PointX> repairPoints = {start, mid, end};
             params->ctrl.centerEdge = Bezier(0.02, repairPoints); // 三阶贝塞尔曲线拟合
             params->ctrl.fitting = true;                          // 控制中心拟合标志
             timeout = 0;                                          // 超时计数
             countRes = 0;

         }
 
         //[04] 入库检测
         if (params->config.spot) // 车位停车使能
         {
            //  if (spots.spotEnable[0] || spots.spotEnable[1]) // 1/2号车位
            //  {
            //      if (spots.forks.size() > 0)
            //      {
            //          if ((spots.forks[0].y + spots.forks[0].height / 2) > ROWSIMAGE * spotUp + 10) // 入库距离判定
            //          {
            //              spots.times++;
            //              if (spots.times > 1)
            //              {
            //                  spots.times = 0;
            //                  setStep(Step::ENTER);       // 设置停车场新步骤
            //                  pointsEdgeLeftPast.clear(); // 清空入库路径
            //                  pointsEdgeRightPast.clear();
            //              }
            //          }
            //      }
            //  }
             if (spots.spotEnable[2] || spots.spotEnable[3]) // 3/4号车位
             {
                 if (spots.forks.size() == 2)
                 {
                    //printf("入库%d\n    目标%d\n",(spots.forks[1].y + spots.forks[1].height / 2),(ROWSIMAGE * spotDown + params->config.down_fork_count));
                     if ((spots.forks[1].y + spots.forks[1].height / 2) > ROWSIMAGE * spotDown + params->config.down_fork_count) // 入库距离判定
                     {
                         spots.times++;
                         if (spots.times > 1)
                         {
                             spots.times = 0;
                             setStep(Step::ENTER);       // 设置停车场新步骤
                             timeout1=0;
                             park_enable_flag = false;
                             turn_left_flag= false;
                             pointsEdgeLeftPast.clear(); // 清空入库路径
                             pointsEdgeRightPast.clear();
                         }
                     }
                 }
             }
         }

         break;
     }
 
     case Step::ENTER: // 驶入停车位
     {
         timeout++;
         if (timeout < params->config.enter_ku_turn_time) // 入库转向
         {
             if (spots.spotEnable[0] || (!spots.spotEnable[1] && spots.spotEnable[2])) // 1/3号车位
                 replanTracking(true);                                                 // 入库车道线重绘
             else if (spots.spotEnable[1] || spots.spotEnable[3])                      // 2/4号车位
                 replanTracking(false);                                                // 入库车道线重绘
         }
         else
         {
             // Track重新捕获正常车道线
            //  int height = 0;
            //  if (params->track->pointsEdgeLeft.size() > COLSIMAGE / 2 && params->track->pointsEdgeRight.size() > COLSIMAGE / 2)
            //  {
            //      for (int i = 1; i <= 10; i++)
            //      {
            //          height += params->track->pointsEdgeLeft[params->track->pointsEdgeLeft.size() - i].x;
            //          height += params->track->pointsEdgeRight[params->track->pointsEdgeRight.size() - i].x;
            //      }
            //      height = height / 20;
            //  }
 
            //  if (height > ROWSIMAGE * 0.7) // 入库结束
            //  {
            //      spots.countRes++;
            //      if (spots.countRes > 2)
            //      {
            //          printf("入库完成\n");
            //          setStep(Step::PARKING); // 停车完成
            //      }
            //  }
 
             // 入库直行
             params->track->pointsEdgeLeft.clear();  // 清空数据
             params->track->pointsEdgeRight.clear(); // 清空数据
             // 左车道线
             PointX startPoint = PointX(ROWSIMAGE - 30, COLSIMAGE * 0.2);                                    // 入库补线起点:固定左下角
             PointX endPoint = PointX(50, COLSIMAGE * 0.35);                                                 // 入库补线终点
             PointX midPoint = PointX((startPoint.x + endPoint.x) * 0.5, (startPoint.y + endPoint.y) * 0.5); // 入库补线中点
             vector<PointX> repairPoints = {startPoint, midPoint, endPoint};
             params->track->pointsEdgeLeft = Bezier(0.02, repairPoints); // 三阶贝塞尔曲线拟合
 
             // 右车道
             startPoint = PointX(ROWSIMAGE - 30, COLSIMAGE * 0.8);                                    // 入库补线起点:固定左下角
             endPoint = PointX(50, COLSIMAGE * 0.65);                                                 // 入库补线终点
             midPoint = PointX((startPoint.x + endPoint.x) * 0.5, (startPoint.y + endPoint.y) * 0.5); // 入库补线中点
             repairPoints = {startPoint, midPoint, endPoint};
             params->track->pointsEdgeRight = Bezier(0.02, repairPoints); // 三阶贝塞尔曲线拟合

         }
 
         pointsEdgeLeftPast.push_back(params->track->pointsEdgeLeft); // 记录入库路径
         pointsEdgeRightPast.push_back(params->track->pointsEdgeRight);
        
         if (timeout > params->config.enter_ku_timeout)           // 转向超时 19
         {
             printf("超时入库完成\n");
             setStep(Step::PARKING); // 停车完成
             timeout = 0;
         }
         break;
     }
 
     case Step::PARKING: // 停车
     {
         params->ctrl.stop = true; // 停车标志
         timeout++;
         if (timeout > 7)        // 停车计时
             setStep(Step::EXIT); // 出库
 
         break;
     }
 
     case Step::EXIT: // 出库
     {
         inpark_falg = false;
         params->ctrl.stop = false; // 停车标志
         params->ctrl.back = true;  // 倒车
 
         if (pointsEdgeLeftPast.size() < 3 || pointsEdgeRightPast.size() < 3)
         {
             TRACKOUT_countRes = 0;
             TRACKOUT_time = 0;
             setStep(Step::TRACKOUT); 
             exit_ku_flag=true;
         }
         else
         {
             // 出库轨迹复现
             params->track->pointsEdgeLeft = pointsEdgeLeftPast[pointsEdgeLeftPast.size() - 1];
             params->track->pointsEdgeRight = pointsEdgeRightPast[pointsEdgeRightPast.size() - 1];
             pointsEdgeLeftPast.pop_back(); // 删除最后一组路径
             pointsEdgeRightPast.pop_back();
         }
 
         break;
     }
 
     case Step::TRACKOUT: // 出库巡线
     {
         //timeout++; // 超时计数
         TRACKOUT_time++;
         //[01] 道闸检测
 
 
         //[02] 控制中心重规划
         spots.forks = findParkStation(params->results); // 搜索停车位坐标
         PredictResult resLeft;
         resLeft.score = 0;
         for (int i = 0; i < params->results.size(); i++) // 搜索左转箭头
         {
             if (params->results[i].type == LABEL_LEFT &&
                 params->results[i].width < 100 &&
                 params->results[i].height < 120 &&
                 params->results[i].score > resLeft.score)
                 resLeft = params->results[i];
         }
 
         if (spots.forks.size() > 0 || resLeft.score > 0)
         {
             PredictResult direction;
             if (resLeft.score > 0)
                 direction = resLeft;
             else
                 direction = spots.forks[0];
             PointX start = PointX(ROWSIMAGE - 20, COLSIMAGE / 2 + 15);                // 补线起点：车头
             PointX end = PointX(direction.y, direction.x + direction.width / 2 + 15); // 补线终点：AI标志
             end.y = end.y - 20;
             PointX mid = PointX((start.x + end.x) / 2, (start.y + end.y) / 2);   // 补线中点
             vector<PointX> repairPoints = {start, mid, end};
             params->ctrl.centerEdge = Bezier(0.02, repairPoints); // 三阶贝塞尔曲线拟合
             params->ctrl.fitting = true;                          // 控制中心拟合标志
             if (spots.forks.size() > 0)
             {
                 TRACKOUT_time = 0;
                 //timeout = 0; // 定时入库关闭 | 仅依靠AI标志转向
             }
                 //timeout = 0; // 定时入库关闭 | 仅依靠AI标志转向
             if(second_daoza_flag)
             {
                // if (resLeft.score > 0 && (resLeft.y + resLeft.height / 2) > ROWSIMAGE * params->config.out_turn_left_ratio)//0.27
                // {
                //     //countRes++;
                    printf("满足转弯\n");
                    TRACKOUT_countRes++;
                // } 
             }
         }
 
         // 出库状态切换0.6是45
         //if (timeout > 40)
             //countRes++; // 出库计数器
         if (TRACKOUT_countRes > params->config.pre_out_turn_left_time) //10
         {
            printf("满足转弯计数%d\n",TRACKOUT_countRes);
            params->ctrl.stop = false;
            setStep(Step::FORKOUT); // 设置停车场新步骤
            TRACKOUT_time = 0;
            TRACKOUT_countRes = 0;
            timeout = 0;
            countRes = 0;
         }
 
         break;
     }
 
     case Step::FORKOUT: // 出库岔路转向
     {
         speedUp = 0;
         timeout++;
         
         replanTracking_two(); // 车道线重绘（岔路左转）
         
         // 搜索左转标志
         bool leftSign = false;
         for (int i = 0; i < params->results.size(); i++) // 搜索左转箭头
         {
             if (params->results[i].type == LABEL_LEFT &&
                 params->results[i].width < 100 &&
                 params->results[i].height < 120)
             {
                 leftSign = true;
                 break;
             }
         }
         if (leftSign) // 标志未丢失
             countRes = 0;
         else
             countRes++;
 
         if (timeout > 50 || countRes > params->config.out_turn_left_time) // 转向超时 8
         {
            params->ctrl.countAcc = 0;
            stop_count=0;
            timeout2=0;
            fine_flag = true;
            second_daoza_flag=false;
            not_stop = true;
            params->config.curve = true;
            setStep(Step::STOP);
         }      
 
         break;
     }
     case Step::STOP: // 出库岔路转向
     {
        timeout3 ++;
        if(timeout3 > 15)
        {
            params->ctrl.stop = true;
            std::cout << "-----> [Stop] Game over, system exit!!! <-----" << std::endl;
            std::exit(0); // 程序退出
            timeout3 =0;
            setStep(Step::NONE);
        }   
         break;
     }
     }
 }
 
 /**
  * @brief 图形化显示FSM数据
  *
  * @param img
  */
 void FsmPark::show(Mat &img)
 {
     if (params->mode != FsmMode::PARK)
         return;
 
     putText(img, "[5] Park", Point(COLSIMAGE / 2 - 50, 20),
             cv::FONT_HERSHEY_TRIPLEX, 0.5, cv::Scalar(0, 255, 0), 0.5);
 
     // 绘制边缘点
     for (int i = 0; i < params->track->pointsEdgeLeft.size(); i++)
     {
         circle(img, Point(params->track->pointsEdgeLeft[i].y, params->track->pointsEdgeLeft[i].x), 2,
                Scalar(0, 255, 0), -1); // 绿色点
     }
     for (int i = 0; i < params->track->pointsEdgeRight.size(); i++)
     {
         circle(img, Point(params->track->pointsEdgeRight[i].y, params->track->pointsEdgeRight[i].x), 2,
                Scalar(0, 255, 255), -1); // 黄色点
     }
 
     // 绘制中心点集
     if (params->ctrl.fitting)
     {
         for (int i = 0; i < params->ctrl.centerEdge.size(); i++)
             circle(img, Point(params->ctrl.centerEdge[i].y, params->ctrl.centerEdge[i].x), 1, Scalar(0, 0, 255), -1);
     }
 
     string str = "Enable";
     switch (step)
     {
     case Step::FORKIN:
         str = "Forkin";
         break;
     case Step::TRACKIN:
     {
         str = "Trackin";
         for (int i = 0; i < spots.forks.size(); i++) // 绘制停车位箭头标志
         {
             putText(img, to_string(i + 1), Point(spots.forks[i].x + spots.forks[i].width / 2, spots.forks[i].y + spots.forks[i].height / 2),
                     cv::FONT_HERSHEY_TRIPLEX, 0.5, cv::Scalar(0, 0, 255), 0.5);
             cv::Rect rect(spots.forks[i].x, spots.forks[i].y, spots.forks[i].width, spots.forks[i].height);
             cv::rectangle(img, rect, cv::Scalar(0, 0, 255), 1);
         }
 
         // 透视变换视角
         Mat imgIpm = Mat::zeros(Size(COLSIMAGEIPM, ROWSIMAGEIPM), CV_8UC3); // 创建全黑图像
         for (int i = 0; i < spots.carsIpm.size(); i++)
             circle(imgIpm, Point(spots.carsIpm[i].x, spots.carsIpm[i].y), 3, Scalar(0, 0, 255), -1);
 
         for (int i = 0; i < spots.forksIpm.size(); i++)
             circle(imgIpm, Point(spots.forksIpm[i].x, spots.forksIpm[i].y), 3, Scalar(0, 255, 0), -1);
 
         // 车位已停车辆绘制
         if (!spots.spotEnable[0] && spots.forks.size() > 0) // 1号车位
         {
             cv::Rect rect(0, spots.forks[0].y - 10, 60, spots.forks[0].height + 20);
             cv::rectangle(img, rect, cv::Scalar(0, 0, 255), 1);
         }
         if (!spots.spotEnable[1] && spots.forks.size() > 0) // 2号车位
         {
             cv::Rect rect(COLSIMAGE - 61, spots.forks[0].y - 10, 60, spots.forks[0].height + 20);
             cv::rectangle(img, rect, cv::Scalar(0, 0, 255), 1);
         }
         if (!spots.spotEnable[2] && spots.forks.size() > 1) // 3号车位
         {
             cv::Rect rect(0, spots.forks[1].y - 10, 60, spots.forks[1].height + 20);
             cv::rectangle(img, rect, cv::Scalar(0, 0, 255), 1);
         }
         if (!spots.spotEnable[3] && spots.forks.size() > 1) // 4号车位
         {
             cv::Rect rect(COLSIMAGE - 61, spots.forks[1].y - 10, 60, spots.forks[1].height + 20);
             cv::rectangle(img, rect, cv::Scalar(0, 0, 255), 1);
         }
         savePicture("../res/samples/imgs/", imgIpm);
         savePicture("../res/samples/imgs/", img);
         break;
     }
     case Step::ENTER:
         str = "Enter";
         break;
     case Step::PARKING:
         str = "Parking";
         break;
     case Step::EXIT:
         str = "Exit";
         break;
     case Step::TRACKOUT:
         str = "TRACKOUT";
         break;
     case Step::FORKOUT:
         str = "Forkout";
         break;
     default:
         break;
     }
     putText(img, "PARK - " + str, Point(100, 50), cv::FONT_HERSHEY_TRIPLEX, 0.5, cv::Scalar(0, 255, 0), 0.5);
 }
 
 /**
  * @brief 停车场数据复位
  *
  */
 void FsmPark::reset()
 {
     countSes = 0;      // AI场景识别计数器
     timeout = 0;       // 超时计数器
     step = Step::NONE; // 停车步骤
     waiting = false;   // 停车等待使能
     countWait = 0;     // 停车等待计数器
     countOut = 0;      // 出库检测计数
     countIn = 0;       // 入库矫正计数器
     speedUp = 0;       // 出库加速延迟计数器
     countFlow = 0;     // 直行计数器
 }
 
 /**
  * @brief 设置下阶段
  *
  * @param step
  */
 void FsmPark::setStep(Step st)
 {
     countRes = 0; // AI场景识别计数器
     countSes = 0; // 场次计数器
     timeout = 0;  // 超时计数器
     step = st;    // 停车步骤
     countIn = 0;  // 入库矫正计数器
     countFlow = 0;
     params->ctrl.back = false; // 倒车失能
 }
 
 /**
  * @brief 车道线重绘（岔路左转）
  *
  */
 void FsmPark::replanTracking()
 {
     params->track->pointsEdgeLeft.clear();  // 清空原来数据
     params->track->pointsEdgeRight.clear(); // 清空原来数据
 
     // 左车道线
     PointX startPoint = PointX(ROWSIMAGE - 10, 1);                                                // 入库补线起点:固定左下角
     PointX endPoint = PointX(ROWSIMAGE / 3, 1 );                                                   // 入库补线终点
     PointX midPoint = PointX((startPoint.x + endPoint.x) * 0.3 , (startPoint.y + endPoint.y) / 2); // 入库补线中点
     vector<PointX> repairPoints = {startPoint, midPoint, endPoint};
     vector<PointX> modifyEdge = Bezier(0.02, repairPoints); // 三阶贝塞尔曲线拟合
     params->track->pointsEdgeLeft = modifyEdge;
 
     // 右车道线
     startPoint = PointX(ROWSIMAGE - 10, COLSIMAGE * 0.8);                                  // 入库补线起点:固定左下角
     endPoint = PointX(ROWSIMAGE / 3, 30);                                                  // 入库补线终点
     midPoint = PointX((startPoint.x + endPoint.x) * 0.3 , (startPoint.y + endPoint.y) / 2); // 入库补线中点
     repairPoints = {startPoint, midPoint, endPoint};
     modifyEdge = Bezier(0.02, repairPoints); // 三阶贝塞尔曲线拟合
     params->track->pointsEdgeRight = modifyEdge;
 
    //  // 四阶贝塞尔控制点，保证左转平滑
    //  PointX p0 = PointX(ROWSIMAGE - 10, COLSIMAGE * 0.2); // 起点：车头左侧
    //  PointX p1 = PointX(ROWSIMAGE * 0.75, COLSIMAGE * 0.2 + 10 ); 
    //  PointX p2 = PointX(ROWSIMAGE * 0.5, COLSIMAGE * 0.1 + 10); 
    //  PointX p3 = PointX(ROWSIMAGE * 0.25, COLSIMAGE * 0.1); 
    //  PointX p4 = PointX(ROWSIMAGE / 3, COLSIMAGE * 0.05); // 终点：直道左侧
 
    //  vector<PointX> leftControl = {p0, p1, p2, p3, p4};
    //  params->track->pointsEdgeLeft = Bezier(0.01, leftControl); // dt 0.01，点密集，平滑
 
    //  // 右车道线
    //  p0 = PointX(ROWSIMAGE - 10, COLSIMAGE * 0.8);
    //  p1 = PointX(ROWSIMAGE * 0.75, COLSIMAGE * 0.8 + 10);
    //  p2 = PointX(ROWSIMAGE * 0.5, COLSIMAGE * 0.5 + 10);
    //  p3 = PointX(ROWSIMAGE * 0.25, COLSIMAGE * 0.5);
    //  p4 = PointX(ROWSIMAGE / 3, COLSIMAGE * 0.05);
 
    //  vector<PointX> rightControl = {p0, p1, p2, p3, p4};
    //  params->track->pointsEdgeRight = Bezier(0.01, rightControl);
  
 }
 
 void FsmPark::replanTracking_two()
 {
     params->track->pointsEdgeLeft.clear();  // 清空原来数据
     params->track->pointsEdgeRight.clear(); // 清空原来数据
 
     // 左车道线
     PointX startPoint = PointX(ROWSIMAGE - 10, 1 );                                                // 入库补线起点:固定左下角
     PointX endPoint = PointX(ROWSIMAGE / 3, 1 );                                                   // 入库补线终点
     PointX midPoint = PointX((startPoint.x + endPoint.x) * 0.3 + 50, (startPoint.y + endPoint.y) / 2 +100); // 入库补线中点
     vector<PointX> repairPoints = {startPoint, midPoint, endPoint};
     vector<PointX> modifyEdge = Bezier(0.02, repairPoints); // 三阶贝塞尔曲线拟合
     params->track->pointsEdgeLeft = modifyEdge;
 
     // 右车道线
     startPoint = PointX(ROWSIMAGE - 10, COLSIMAGE * 0.8);                                  // 入库补线起点:固定左下角
     endPoint = PointX(ROWSIMAGE / 3, 30);                                                  // 入库补线终点
     midPoint = PointX((startPoint.x + endPoint.x) * 0.3 + 50 , (startPoint.y + endPoint.y) / 2 +100); // 入库补线中点
     repairPoints = {startPoint, midPoint, endPoint};
     modifyEdge = Bezier(0.02, repairPoints); // 三阶贝塞尔曲线拟合
     params->track->pointsEdgeRight = modifyEdge;
 
 }
 /**
  * @brief 停车入库车道线重绘
  *
  * @param left true：左转 | false：右转
  */
 void FsmPark::replanTracking(bool left)
 {
     params->track->pointsEdgeLeft.clear();  // 清空原来数据
     params->track->pointsEdgeRight.clear(); // 清空原来数据
 
     if (left)
     {
         // 左车道线
         PointX startPoint = PointX(ROWSIMAGE - 10, 1);                                                // 入库补线起点:固定左下角
         PointX endPoint = PointX(ROWSIMAGE / 3, 1);                                                   // 入库补线终点
         PointX midPoint = PointX((startPoint.x + endPoint.x) * 0.3 - 50 , (startPoint.y + endPoint.y) / 2 - 150); // 入库补线中点
         vector<PointX> repairPoints = {startPoint, midPoint, endPoint};
         vector<PointX> modifyEdge = Bezier(0.02, repairPoints); // 三阶贝塞尔曲线拟合
         params->track->pointsEdgeLeft = modifyEdge;
         // 右车道线
         startPoint = PointX(ROWSIMAGE - 10, COLSIMAGE * 0.8);                                  // 入库补线起点:固定左下角
         endPoint = PointX(ROWSIMAGE / 3, 1);                                                   // 入库补线终点
         midPoint = PointX((startPoint.x + endPoint.x) * 0.3 - 50, (startPoint.y + endPoint.y) / 2 - 150); // 入库补线中点
         repairPoints = {startPoint, midPoint, endPoint};
         modifyEdge = Bezier(0.02, repairPoints); // 三阶贝塞尔曲线拟合
         params->track->pointsEdgeRight = modifyEdge;
     }
     else
     {
         // 左车道线
         PointX startPoint = PointX(ROWSIMAGE - 10, COLSIMAGE * 0.2);                                  // 入库补线起点:固定左下角
         PointX endPoint = PointX(ROWSIMAGE / 3, COLSIMAGE - 1);                                       // 入库补线终点
         PointX midPoint = PointX((startPoint.x + endPoint.x) * 0.3, (startPoint.y + endPoint.y) / 2); // 入库补线中点
         vector<PointX> repairPoints = {startPoint, midPoint, endPoint};
         vector<PointX> modifyEdge = Bezier(0.02, repairPoints); // 三阶贝塞尔曲线拟合
         params->track->pointsEdgeLeft = modifyEdge;
         // 右车道线
         startPoint = PointX(ROWSIMAGE - 10, COLSIMAGE - 1);                                    // 入库补线起点:固定左下角
         endPoint = PointX(ROWSIMAGE / 3, COLSIMAGE - 1);                                       // 入库补线终点
         midPoint = PointX((startPoint.x + endPoint.x) * 0.3, (startPoint.y + endPoint.y) / 2); // 入库补线中点
         repairPoints = {startPoint, midPoint, endPoint};
         modifyEdge = Bezier(0.02, repairPoints); // 三阶贝塞尔曲线拟合
         params->track->pointsEdgeRight = modifyEdge;
     }
 }
 
 /**
  * @brief 搜索AI标志
  *
  * @param label
  * @return true
  * @return false
  */
 bool FsmPark::findSymbols(vector<PredictResult> results, int label)
 {
     for (int i = 0; i < results.size(); i++)
     {
         if (results[i].type == label) // AI标志
             return true;
     }
 
     return false;
 }
 
 /**
  * @brief 搜索AI标志（最顶上的一个）
  *
  * @param label
  * @param target 目标标志信息
  * @return true
  * @return false
  */
 bool FsmPark::findSymbols(vector<PredictResult> results, int label, PredictResult &target)
 {
     bool res = false;
     target.y = ROWSIMAGE - 1;
     for (int i = 0; i < results.size(); i++)
     {
         if (results[i].type == label) // AI标志
         {
             if (results[i].y < target.y && results[i].width < 120 && results[i].height < 120)
             {
                 target = results[i];
                 res = true; // 搜索到目标AI
             }
         }
     }
 
     return res;
 }
 
 /**
  * @brief 搜索停车位坐标
  *
  * @param results
  */
 vector<PredictResult> FsmPark::findParkStation(vector<PredictResult> results)
 {
     vector<PredictResult> resFork;
     for (int i = 0; i < results.size(); i++)
     {
         if (results[i].type == LABEL_FORK && results[i].width < 100 && results[i].height < 120 && results[i].y > 15)
             resFork.push_back(results[i]);
     }
 
     vector<PredictResult> resSpot;   // size=0:无停车位，size=1:停车位1/2，size=2:停车位1/2/3/4
     vector<PredictResult> resFilter; // 滤波后的坐标
 
     if (resFork.size() < 1) // 未检测AI标志
         return resSpot;
 
     resFilter.push_back(resFork[0]);
     for (int i = 0; i < resFork.size(); i++)
     {
         for (int n = 0; n < resFilter.size(); n++)
         {
             PointX centerFilter = getResultCenter(resFilter[n]);
             PointX centerResult = getResultCenter(resFork[i]);
             if (centerFilter.x > 0 && centerFilter.y > 0 &&
                 centerResult.x > 0 && centerResult.y > 0) // 数据有效
             {
                 if (abs(centerFilter.y - centerResult.y) > 30) // 两个坐标不重叠
                 {
                     bool newFork = true;
                     for (int y = 0; y < resFilter.size(); y++) // 重复筛选
                     {
                         PointX centerF = getResultCenter(resFilter[y]);
                         if (abs(centerF.y - centerResult.y) < 30) // 数据重复
                         {
                             newFork = false;
                             break;
                         }
                     }
                     if (newFork)
                         resFilter.push_back(resFork[i]);
                     else if (resFork[i].score > resFilter[n].score) // 更新数据
                         resFilter[n] = resFork[i];
                 }
                 else if (resFork[i].score > resFilter[n].score) // 更新数据
                     resFilter[n] = resFork[i];
             }
         }
     }
 
     if (resFilter.size() == 1) // 一个车位
         resSpot = resFilter;
     else if (resFilter.size() == 2) // 两个车位标识
     {
         if ((resFilter[0].y + resFilter[0].height / 2) < (resFilter[1].y + resFilter[1].height / 2))
             resSpot = resFilter;
         else // 车位号重新排序
         {
             resSpot.push_back(resFilter[1]);
             resSpot.push_back(resFilter[0]);
         }
     }
 
     return resSpot;
 }
 
 /**
  * @brief 获取AI检测目标的质心坐标
  *
  * @param res
  * @return PointX
  */
 PointX FsmPark::getResultCenter(PredictResult res)
 {
     PointX center;
     center.x = res.x + res.width / 2;
     center.y = res.y + res.height / 2;
 
     if (center.x < 0)
         center.x = 0;
     else if (center.x > COLSIMAGE)
         center.x = COLSIMAGE;
 
     if (center.y < 0)
         center.y = 0;
     else if (center.y > ROWSIMAGE)
         center.y = ROWSIMAGE;
 
     return center;
 }
 
 /**
  * @brief 检测停车位上是否有车
  *
  * @param results
  * @return vector<PredictResult>
  */
 void FsmPark::findParkCars(vector<PredictResult> results)
 {
     // 数据复位
     for (int i = 0; i < spots.carPark.size(); i++)
         spots.carPark[i].score = 0;
 
     if (spots.forks.size() != 2) // 基于岔路标志检测车位
         return;
 
     if (spots.forks[1].y < ROWSIMAGE / 4) // 图像清晰度限制
         return;
 
     //[01] 检索智能车坐标
     vector<PredictResult> cars;
     for (int i = 0; i < results.size(); i++)
     {
         if (results[i].type == LABEL_ICAR && results[i].width < 150 && results[i].height < 120)
         {
             if (results[i].height <= results[i].width * 2.2)
                 cars.push_back(results[i]);
         }
     }
 
     // 1/2号车位停车检测
     int errX = 60;
     int errY = 40;
 
     // IPM透视变换
     int x = spots.forks[0].x + spots.forks[0].width / 2;
     int y = spots.forks[0].y + spots.forks[0].height / 2;
     Point2d spot1Ipm = ipm.homography(Point2d(x, y)); // 透视变换
     x = spots.forks[1].x + spots.forks[1].width / 2;
     y = spots.forks[1].y + spots.forks[1].height / 2;
     Point2d spot2Ipm = ipm.homography(Point2d(x, y)); // 透视变换
 
     spots.forksIpm.clear();
     spots.carsIpm.clear();
     spots.forksIpm.push_back(spot1Ipm);
     spots.forksIpm.push_back(spot2Ipm);
     for (int j = 0; j < cars.size(); j++)
     {
         int carX = cars[j].x + cars[j].width / 2;
         int carY = cars[j].y + cars[j].height / 2;
         Point2d carIpm = ipm.homography(Point2d(carX, carY)); // 透视变换
         spots.carsIpm.push_back(carIpm);
         if (carIpm.x < spot2Ipm.x - errX && carIpm.y > spot1Ipm.y && carIpm.y < spot2Ipm.y) // 3号车位
         {
             if (cars[j].score > spots.carPark[2].score)
                 spots.carPark[2] = cars[j];
         }
         else if (carIpm.x > spot2Ipm.x + errX && carIpm.y > spot1Ipm.y && carIpm.y < spot2Ipm.y) // 4号车位
         {
             if (cars[j].score > spots.carPark[3].score)
                 spots.carPark[3] = cars[j];
         }
         else if (carIpm.x < spot1Ipm.x - errX && carIpm.y <= spot1Ipm.y) // 1号车位
         {
             if (cars[j].score > spots.carPark[0].score)
                 spots.carPark[0] = cars[j];
         }
         else if (carIpm.x > spot1Ipm.x + errX && carIpm.y <= spot1Ipm.y) // 2号车位
         {
             if (cars[j].score > spots.carPark[1].score)
                 spots.carPark[1] = cars[j];
         }
     }
 }
 