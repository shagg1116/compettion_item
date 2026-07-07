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
 * @file busy.cpp
 * @author Leo (leo@saishukeji.com)
 * @brief 避障（施工区）控制
 * @version 0.1
 * @date 2025-05-12
 *
 * @copyright Copyright (c) 2025
 *
 */

#include "fsm/busy.hpp"
bool enable_CONE = false;//我写的防止误触发FORK
bool is_person = false;
int right_cone_count = 0;//右桶的计数
int person_lost  = 0;
int person_count = 0;
vector<PointX> pointsEdgeLeft_person_last;  // 赛道左边缘点集
vector<PointX> pointsEdgeRight_person_last; // 赛道右边缘点集
#define Is_Cone_Inside_Road(index, row)   (yellow_cones[index].x + yellow_cones[index].width > params->track->pointsEdgeLeft[row].y && params->track->pointsEdgeRight[row].y > yellow_cones[index].x)


/**
 * @brief Construct a new Fsm Park
 *
 * @param par
 */
FsmBusy::FsmBusy(std::shared_ptr<Params> par)
    : FSMState(FsmMode::BUSY, par)
{
}

/**
 * @brief Destroy the Fsm Park
 *
 */
FsmBusy::~FsmBusy()
{
}

/**
 * @brief 检查状态切换
 *
 * @return FsmMode 切换后的状态
 */
FsmMode FsmBusy::getMode()
{
    if ((enable && params->config.busy) || enable_CONE)
        return FsmMode::BUSY;
    else
    {
        if(params->mode == FsmMode::CROSS)
        {
            return FsmMode::CROSS;
        }
        else
        {
            return FsmMode::NORMAL;
        }
    }
}

/**
 * @brief 运行FSM状态（循环主程序）
 *
 */
void FsmBusy::run(Mat &img)
{
    if (!params->config.busy) // 该模式未启用
        return;
    
    if(enable_CONE)
    {
        corss_timeout++;
        for (int i = 0; i < params->results.size(); i++)
        {
            if (params->results[i].type == LABEL_CROSS) // 斑马线标志检测
            {
                corss_count++;
                //printf("斑马线准备退出BUSY\n");
                break;
            }
        }
        if(corss_count > 6 || corss_timeout > 18)
        {
            printf("busy退出count%d timer%d\n",corss_count,corss_timeout);
            corss_count = 0;
            corss_timeout = 0;
            enable_CONE = false;
            right_cone_count = 0;
        }
    }
    enable = false; // 场景检测使能标志
    resultObs = PredictResult();
    if (params->track->pointsEdgeLeft.size() < ROWSIMAGE / 2 ||
        params->track->pointsEdgeRight.size() < ROWSIMAGE / 2)
        return;

    if (slowing)
    {
        timeout++;
        enable = true; // 场景检测使能标志   下面写了看到锥桶和人就使能
        if (timeout > 10)
            slowing = false;
    }

    // 施工区标志检测
    for (int i = 0; i < params->results.size(); i++)
    {
        if (params->results[i].type == LABEL_BUSY)
        {
            if (params->results[i].height < 100 && params->results[i].width < 80)
            {
                enable_CONE = true;
                enable = true;//我加的
                countRec++;
                timeout = 0;
                break;
            }
        }
    }
    if (countRec > 3)
    {
        slowing = true; // 减速使能
        timeout = 0;
    }
    if (countRec > 0)
    {
        countSes++;
        if (countSes > 6)
            countRec = 0;
    }

    // 锥桶 + 行人检测
    vector<PredictResult> resultsObs; // AI检测数据
    for (int i = 0; i < params->results.size(); i++)
    {
        if (params->results[i].type == LABEL_PERSON && (params->results[i].y + params->results[i].height) > ROWSIMAGE * params->config.people_ratio) // AI标志距离计算
        {
            person_count++;
            if(person_count >= 4)
            {
                resultsObs.push_back(params->results[i]);
            }
        }
        else if(params->results[i].type == LABEL_PERSON)
        {
            is_person = true;
        }
        if(params->results[i].type == LABEL_CONE)
        {
            resultsObs.push_back(params->results[i]);
        }
    }

    if (resultsObs.size() <= 0)
    {
        if(person_lost == 1)
        {
            person_count = 0;
            person_lost = 0;
        }
        return;
    }

    timeout = 5;
    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
            // 选取距离最近的锥桶
        int areaMax = 0; // 框面积
        int index = 0;   // 目标序号
        for (int i = 0; i < resultsObs.size(); i++)
        {
            int area = resultsObs[i].width * resultsObs[i].height;
            if (area >= areaMax)
            {
                index = i;
                areaMax = area;
            }
        }
        resultObs = resultsObs[index];
        enable = true; // 场景检测使能标志

        // 障碍物方向判定（左/右）
        int row = 0, width = COLSIMAGE;
        for (size_t i = 0; i < params->track->pointsEdgeLeft.size(); i++)
        {
            int w = abs(resultObs.y - params->track->pointsEdgeLeft[i].x);
            if (resultsObs[index].type == LABEL_PERSON)
            {
                w = abs(resultObs.y + resultObs.height - params->track->pointsEdgeLeft[i].x);
            }
            else
            {
            }
            if (w < 2)
            {
                row = i;
                break;
            }
            if (w < width)
            {
                width = w;
                row = i;
            }
        }
        if (row > params->track->pointsEdgeRight.size() - 1)
            row = params->track->pointsEdgeRight.size() - 1;

        // 路径重规划
        int disLeft = resultsObs[index].x - (params->track->pointsEdgeLeft[row].y);
        int disRight = params->track->pointsEdgeRight[row].y - (resultsObs[index].x + resultsObs[index].width);

        bool hsv_detected = false;
        bool isCone = false;
        bool is_cone_pass = false;
        int people_hsv_x = 0, people_hsv_y = 0, people_hsv_width = 0, people_hsv_height = 0;
        int bottom_max = 0;
            if (resultsObs[index].type == LABEL_PERSON) // 行人避障
            {
                printf("行人!\n");
                //curtailTracking(false);                 // 缩减优化车道线（双车道→单车道）
                // 使用HSV检测红色和紫色人
                /*
                people_predicts = hsv_find_red_purple_people(img,5);//filter_hsv_people_less_than_area
                        // 4. 检查HSV检测结果
                if (!people_predicts.empty())
                {
                    for (size_t i = 0; i < people_predicts.size(); i++)
                    {
                        //只关注图像中下部区域，忽略远处（太小）或太近（超出视野）的行人
                        if  (  (people_predicts[i].y + people_predicts[i].height / 2) >= 20    
                            && (people_predicts[i].y + people_predicts[i].height / 2) <= 250  
                            && (people_predicts[i].x + people_predicts[i].width / 2) <=  params->track->pointsEdgeRight[1].y
                            && (people_predicts[i].x + people_predicts[i].width / 2) >= params->track->pointsEdgeLeft[1].y
                            )
                        {
                            hsv_detected = true;
                            //cout << "\033[33m[HSV]: 识别到行人\033[0m" << endl;
                            people_hsv_x = people_predicts[i].x;
                            people_hsv_y = people_predicts[i].y;
                            people_hsv_width = people_predicts[i].width;
                            people_hsv_height = people_predicts[i].height;
                        }
                    }
                }
                // 5. 处理检测结果
                if (!hsv_detected)
                {
                    //is_start_hsv_find_people = false; // 关闭HSV检测模式
                    //isPeople = false;
                    printf("没有检测到色块!\n");
                    return ;
                }*/
                 // 6. 选取最近的行人
                 /*
                for (size_t i = 0; i < people_predicts.size(); i++)
                {
                    int bottom = people_predicts[i].y + people_predicts[i].height;
                    if (bottom >= bottom_max)
                    {
                        index = i;
                        bottom_max = bottom;
                    }
                }*/

                // 7. 计算行人位置
                if (params->track->pointsEdgeLeft.empty() || params->track->pointsEdgeRight.empty())
                {
                    return ;
                }
                 //! People_left
                if (abs(disLeft) <= abs(disRight))// Is_People_Inside_Road(index, row) &&
                {
                    printf("左人!\n");
                    //先用右边线-赛道宽度 = 左边线 并替换当前的左边线
                    curtailTracking(false);
                    /*if (params->track->pointsEdgeRight.size() < params->track->pointsEdgeLeft.size())
                    params->track->pointsEdgeLeft.resize(params->track->pointsEdgeRight.size());

                    //for (size_t i = 0; i < params->track->pointsEdgeLeft.size(); i++)
                    //{
                    //    params->track->pointsEdgeLeft[i].y = params->track->pointsEdgeRight[i].y - RoadWidth[i];
                    //}

                    vector<PointX> points(4);
                    points[0] = params->track->pointsEdgeLeft[row * 0.2];//row距离底部的位置
                    points[1] = { resultObs.y + resultObs.height * 3 / 2, resultObs.x + resultObs.width + 35};
                    points[2] = { (resultObs.y + resultObs.height * 3 / 2 + resultObs.y) / 2, resultObs.x + resultObs.width + 35};
                    //points[0] = params->track->pointsEdgeLeft[row / 4];

                    if (resultObs.y > params->track->pointsEdgeLeft[params->track->pointsEdgeLeft.size() - 1].x)
                    {
                        points[3] = params->track->pointsEdgeLeft[params->track->pointsEdgeLeft.size() - 1];
                    }
                    else
                    {
                        points[3] = { resultObs.y, resultObs.x + resultObs.width };
                    }
                    points[3] = { resultObs.y, resultObs.x + resultObs.width+ 10};
                    params->track->pointsEdgeLeft.resize((size_t)row *0.2);//：容器会销毁并删除末尾的元素，直到其大小变为 n
                    vector<PointX> repair = Bezier(0.01, points);
                    for (size_t i = 0; i < repair.size(); i++)
                    {
                        params->track->pointsEdgeLeft.push_back(repair[i]);
                    }*/
                    pointsEdgeLeft_person_last = params->track->pointsEdgeLeft;
                    person_lost = 1;

                }
                //! People_right
                else if (abs(disLeft) > abs(disRight) && people_hsv_y <= 240)// Is_People_Inside_Road(index, row) &&
                {
                    printf("右人!\n");
                    //先用左边线-赛道宽度 = 右边线 并替换当前的右边线
                    curtailTracking(true);
                    /*
                    if (params->track->pointsEdgeRight.size() > params->track->pointsEdgeLeft.size())
                    params->track->pointsEdgeRight.resize(params->track->pointsEdgeLeft.size());

                    //for (size_t i = 0; i < params->track->pointsEdgeRight.size(); i++)
                    //{
                    //    params->track->pointsEdgeRight[i].y = params->track->pointsEdgeLeft[i].y + RoadWidth[i];
                    //}

                    vector<PointX> points(4);
                    //points[0] = params->track->pointsEdgeRight[row / 4];
                    points[0] = params->track->pointsEdgeRight[row * 0.3];//row距离底部的位置
                    points[1] = { resultObs.y + resultObs.height * 3 / 2, resultObs.x - resultObs.width + 25};//cone_bezier_more_far
                    points[2] = { (resultObs.y + resultObs.height * 3 / 2 + resultObs.y) / 2, resultObs.x - resultObs.width + 25};

                    if (people_hsv_y > params->track->pointsEdgeRight[params->track->pointsEdgeRight.size() - 1].x)
                    {
                        points[3] = params->track->pointsEdgeRight[params->track->pointsEdgeRight.size() - 1];
                    }
                    else
                    {
                        points[3] = { resultObs.y, resultObs.x + resultObs.width };
                    }

                    params->track->pointsEdgeRight.resize((size_t)row *0.3);//：容器会销毁并删除末尾的元素，直到其大小变为 n
                    vector<PointX> repair = Bezier(0.01, points);
                    for (size_t i = 0; i < repair.size(); i++)
                    {
                        params->track->pointsEdgeRight.push_back(repair[i]);
                    }*/
                    pointsEdgeRight_person_last = params->track->pointsEdgeRight;
                    person_lost = 1;

                }

            }
            else
            {
                corss_timeout = 0;
                corss_count = 0;
                yellow_cones = hsv_find_yellow_cones(img);

                // 4. 检查HSV检测结果
                if (!yellow_cones.empty())
                {
                    for (size_t i = 0; i < yellow_cones.size(); i++)
                    {
                        if (
                                (yellow_cones[i].y + yellow_cones[i].height) >= ROWSIMAGE * 0.3
                            &&  yellow_cones[i].x <= params->track->pointsEdgeRight[1].y
                            &&  yellow_cones[i].x >= params->track->pointsEdgeLeft[1].y
                            )
                        {
                            hsv_detected = true;
                            //cout << "\033[33m[HSV] 识别到 Cone\033[0m" << endl;
                            // break;
                        }
                    }
                }

                if (!hsv_detected)
                    {
                        // HSV检测失败：退出HSV模式，下次允许AI检测
                        //is_start_hsv_find_cones = false;
                        cout << "\033[33m[HSV] 未检测到 Cone , 返回AI检测\033[0m" << endl;
                        isCone = false;
                        return ;
                    }
                enable_CONE = true;
                // 6. 选取最近的锥桶
                int bottom_max = 0;
                int index = 0;
                for (size_t i = 0; i < yellow_cones.size(); i++)
                {
                    int bottom = yellow_cones[i].y + yellow_cones[i].height;
                    if (bottom >= bottom_max)
                    {
                        index = i;
                        bottom_max = bottom;
                    }
                }
        
                if (params->track->pointsEdgeLeft.empty() || params->track->pointsEdgeRight.empty() || yellow_cones.empty())
                {
                    return ;
                }
                // 7. 计算锥桶位置   row距离底部的位置
                int row = params->track->pointsEdgeLeft.size() - (yellow_cones[index].y + yellow_cones[index].height - params->config.rowCutUp);//track.rowCutUp = 
                bool row_out = false;
                //cout << "row: " << row << endl;
                if(row <= 30)
                {
                    is_cone_pass = true;
                    //cout << "cone_pass" << endl;
                }
                if (row < 0 || row >= params->track->pointsEdgeLeft.size())
                {
                    cout << "\033[31m[ERROR] row out of range\033[0m" << endl;
                    row = params->track->pointsEdgeLeft.size() - 1;
                    row_out = true;
                    //return ;
                }
                // 9. 拟线
                //! 锥桶左   Is_Cone_Inside_Road(index, row)函数是检测是否在道路里
                    //PRINT_DANGER_INFO("cone_on_left\n");
                if (abs(disLeft) <= abs(disRight) && right_cone_count>=4) //[1] 障碍物靠左
                {
                    printf("左桶!\n");
                    vector<PointX> points(4);

                    points[0] = params->track->pointsEdgeLeft[row * 0.2];//row距离底部的位置
                    points[1] = { yellow_cones[index].y + yellow_cones[index].height * 3 / 2, yellow_cones[index].x + yellow_cones[index].width - 5};
                    points[2] = { (yellow_cones[index].y + yellow_cones[index].height * 3 / 2 + yellow_cones[index].y) / 2, yellow_cones[index].x + yellow_cones[index].width -5};

                    //if (yellow_cones[index].y > params->track->pointsEdgeLeft[params->track->pointsEdgeLeft.size() - 1].x)
                    if(row_out == false)
                    {
                        points[3] = params->track->pointsEdgeLeft[params->track->pointsEdgeLeft.size() - 1];
                    }
                    else
                    {
                        points[3] = { yellow_cones[index].y, yellow_cones[index].x + yellow_cones[index].width };
                    }
                    params->track->pointsEdgeLeft.resize((size_t)row *0.2);//：容器会销毁并删除末尾的元素，直到其大小变为 n

                    vector<PointX> repair = Bezier(0.01, points);
                    for (size_t i = 0; i < repair.size(); i++)
                    {
                        params->track->pointsEdgeLeft.push_back(repair[i]);
                    }
                }
                else if (abs(disLeft) > abs(disRight)) //[2] 障碍物靠右
                {
                    //! 锥桶右
                    //PRINT_DANGER_INFO("cone_on_right\n");
                    right_cone_count++;
                    printf("右桶!\n");
                    vector<PointX> points(4);

                    points[0] = params->track->pointsEdgeRight[row * 0.2];
                    points[1] = { yellow_cones[index].y + yellow_cones[index].height * 3 / 2, yellow_cones[index].x - yellow_cones[index].width + 60};//cone_bezier_more_far
                    points[2] = { (yellow_cones[index].y + yellow_cones[index].height * 3 / 2 + yellow_cones[index].y) / 2, yellow_cones[index].x - yellow_cones[index].width + 60};

                    if (row_out == false)
                    {
                        points[3] = params->track->pointsEdgeRight[params->track->pointsEdgeRight.size() - 1];
                    }
                    else
                    {
                        points[3] = { yellow_cones[index].y, yellow_cones[index].x };
                    }

                    params->track->pointsEdgeRight.resize((size_t)row *0.2);

                    vector<PointX> repair = Bezier(0.01, points);
                    for (size_t i = 0; i < repair.size(); i++)
                    {
                        params->track->pointsEdgeRight.push_back(repair[i]);
                    }
                }
            }
            /*else
            {
                vector<PointX> points(4); // 三阶贝塞尔曲线
                points[0] = params->track->pointsEdgeLeft[int(row * 0.1)];
                points[1] = {resultsObs[index].y + resultsObs[index].height, resultsObs[index].x + resultsObs[index].width * 1.5};
                points[2] = {(resultsObs[index].y + resultsObs[index].height + resultsObs[index].y) / 2, resultsObs[index].x + resultsObs[index].width * 1.5 };
                if (resultsObs[index].y > params->track->pointsEdgeLeft[params->track->pointsEdgeLeft.size() - 1].x)
                    points[3] = params->track->pointsEdgeLeft[params->track->pointsEdgeLeft.size() - 1];
                else
                    points[3] = {resultsObs[index].y, resultsObs[index].x + resultsObs[index].width};

                params->track->pointsEdgeLeft.resize((size_t)row *0.1); // 删除错误路线
                vector<PointX> repair = Bezier(0.01, points);          // 重新规划车道线
                for (int i = 0; i < repair.size(); i++)
                    params->track->pointsEdgeLeft.push_back(repair[i]);
            }*/
    ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

    // 车道线切除顶行1/5，避免弯道权重过大
    params->track->pointsEdgeLeft.resize(params->track->pointsEdgeLeft.size() * 0.7);
    params->track->pointsEdgeRight.resize(params->track->pointsEdgeRight.size() * 0.7);
}

/**
 * @brief 图形化显示FSM数据
 *
 * @param img
 */
void FsmBusy::show(Mat &img)
{
    if (!enable || params->mode != FsmMode::BUSY)
        return;

    if (resultObs.x > 0 && resultObs.y > 0)
    {
        cv::Rect rect(resultObs.x, resultObs.y, resultObs.width, resultObs.height);
        cv::rectangle(img, rect, cv::Scalar(0, 0, 255), 1);
    }

    putText(img, "[1] Busy", Point(COLSIMAGE / 2 - 50, 20),
            cv::FONT_HERSHEY_TRIPLEX, 0.5, cv::Scalar(0, 255, 0), 0.5);
}

/**
 * @brief 缩减优化车道线（双车道→单车道）
 *
 * @param left
 */
void FsmBusy::curtailTracking(bool left)
{
    if (left) // 向左侧缩进("右人!\n");
    {
        if (params->track->pointsEdgeRight.size() > params->track->pointsEdgeLeft.size())
            params->track->pointsEdgeRight.resize(params->track->pointsEdgeLeft.size());

        for (int i = 0; i < params->track->pointsEdgeRight.size(); i++)
        {
            params->track->pointsEdgeRight[i].y = (params->track->pointsEdgeRight[i].y + params->track->pointsEdgeLeft[i].y) *0.5 + params->config.people_right;
        }
    }
    else // 向右侧缩进printf("左人!\n");
    {
        if (params->track->pointsEdgeRight.size() < params->track->pointsEdgeLeft.size())
            params->track->pointsEdgeLeft.resize(params->track->pointsEdgeRight.size());

        for (int i = 0; i < params->track->pointsEdgeLeft.size(); i++)
        {
            params->track->pointsEdgeLeft[i].y = (params->track->pointsEdgeRight[i].y + params->track->pointsEdgeLeft[i].y) *0.5 + params->config.people_left;
        }
    }
}
     /**
     * @brief 使用HSV颜色空间检测黄色锥桶
     *
     * @param image 输入图像 (BGR格式)
     * @return vector<PredictResult> 检测到的锥桶列表
     */
    vector<PredictResult_my> hsv_find_yellow_cones(const Mat& image)
    {
        vector<PredictResult_my> cones;

        Mat hsv;
        cvtColor(image, hsv, COLOR_BGR2HSV);

        // 定义黄色的HSV范围 (H:20-30) (S:70-255) (V:50-255)
        //Scalar lower_yellow(0, 109, 189);
        // upper_yellow(8, 255, 255);
        Scalar lower_red3(0, 47, 101);
        Scalar upper_red3(9, 255, 255);
        //Scalar lower_red4(160, 100, 100);
        //Scalar upper_red4(180, 255, 255);
        // 创建红色和紫色的掩码
        Mat red_mask_cone, red2_mask_cone;
        inRange(hsv, lower_red3, upper_red3, red_mask_cone);//创建掩码
        //inRange(hsv, lower_red4, upper_red4, red2_mask_cone);
        //Mat yellow_mask;
        //bitwise_or(red_mask_cone, red2_mask_cone, red_mask_cone); // 合并红色掩码
        //inRange(hsv, lower_yellow, upper_yellow, yellow_mask); //用于根据颜色范围创建二值掩码（mask），将图像中落在指定颜色范围内的像素设为白色(255)，其他像素设为黑色(0)。

        // 形态学操作 (去除噪点)
        Mat kernel = getStructuringElement(MORPH_RECT, Size(3, 3));
        morphologyEx(red_mask_cone, red_mask_cone, MORPH_OPEN, kernel);
        morphologyEx(red_mask_cone, red_mask_cone, MORPH_CLOSE, kernel);

        vector<vector<cv::Point>> contours;//contours 是一个二维向量，用于存储检测到的所有轮廓
                                       //外层 vector：包含多个轮廓   内层 vector<Point>：每个轮廓由一系列点组成（多边形顶点）
        findContours(red_mask_cone, contours, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);  

        for (const auto& contour : contours)
        {
            if (contourArea(contour) < 5)
            {
                 cout<<"过滤yellow小区域"<<endl;
                continue;
            }

            Rect rect = boundingRect(contour);//计算并返回能够完全包围给定轮廓的最小直立矩形（轴对齐矩形）

            PredictResult_my cone;
            cone.type = LABEL_CONE;
            cone.label = "cone";
            cone.score = 1.0;
            cone.x = rect.x;// 左上角x坐标
            cone.y = rect.y;// 左上角y坐标  
            cone.width = rect.width;
            cone.height = rect.height;

            cones.push_back(cone);
        }
        return cones;
    }
    /**
     * @brief 使用HSV颜色空间检测People
     *
     * @param image 输入图像 (BGR格式)
     * @return vector<PredictResult> 检测到的People列表
     */
    vector<PredictResult_my> hsv_find_red_purple_people(const Mat& image,int filter_hsv_people_less_than_area)
    {
        vector<PredictResult_my> peoples;

        // 转换为HSV
        Mat hsv;
        cvtColor(image, hsv, COLOR_BGR2HSV);
        //为什么红色需要两个范围？  HSV色相环是圆形的（0-180在OpenCV中）红色位于色相环的两端（0°和180°附近）
        // 定义红色和紫色的HSV范围
        Scalar lower_red1(0, 84, 22);
        Scalar upper_red1(22, 255, 255);
        //Scalar lower_red2(170, 70, 50);
        //Scalar upper_red2(180, 255, 255);
        Scalar lower_purple(122, 2, 26);
        Scalar upper_purple(179, 223, 219);

        // 创建红色和紫色的掩码
        Mat red_mask, purple_mask;
        inRange(hsv, lower_red1, upper_red1, red_mask);
        //Mat red2_mask;
        //inRange(hsv, lower_red2, upper_red2, red2_mask);
        //bitwise_or(red_mask, red2_mask, red_mask); // 合并红色掩码
        inRange(hsv, lower_purple, upper_purple, purple_mask);

        // 合并红色和紫色掩码    全都放在red_mask中
        bitwise_or(red_mask, purple_mask, red_mask);

        // 形态学操作（去除噪点）
        Mat kernel = getStructuringElement(MORPH_RECT, Size(3, 3));
        morphologyEx(red_mask, red_mask, MORPH_OPEN, kernel);
        morphologyEx(red_mask, red_mask, MORPH_CLOSE, kernel);

        // 查找轮廓
        vector<vector<cv::Point>> contours;
        findContours(red_mask, contours, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);

        // 处理轮廓
        for (const auto& contour : contours)
        {
            double area = contourArea(contour);
            if (area < filter_hsv_people_less_than_area)
            {
                //cout<<"过滤人小区域"<<endl;
                continue;
            }

            Rect rect = boundingRect(contour);

            PredictResult_my people;
            people.type = LABEL_PERSON;
            people.label = "all_color_people";
            people.score = 1.0;
            people.x = rect.x;
            people.y = rect.y;
            people.width = rect.width;
            people.height = rect.height;

            peoples.push_back(people);
        }

        return peoples;
    }