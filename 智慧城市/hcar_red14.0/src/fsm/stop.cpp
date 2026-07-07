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
 * @file stop.cpp
 * @author Leo (leo@saishukeji.com)
 * @brief 停车区规划与控制
 * @version 0.1
 * @date 2025-05-12
 *
 * @copyright Copyright (c) 2025
 *
 */

#include "fsm/stop.hpp"
#include "fsm/park.hpp"
/**
 * @brief Construct a new Fsm Park
 *
 * @param par
 */
FsmStop::FsmStop(std::shared_ptr<Params> par)
    : FSMState(FsmMode::STOP, par)
{
}

/**
 * @brief Destroy the Fsm Park
 *
 */
FsmStop::~FsmStop()
{
}

/**
 * @brief 检查状态切换
 *
 * @return FsmMode 切换后的状态
 */
FsmMode FsmStop::getMode()
{
    // 输出场景状态结果
    if(params->mode == FsmMode::PARK)
    {
        return FsmMode::PARK;
    }
    else if (step == Step::NONE || !params->config.stop)
    {
        return FsmMode::NORMAL;
    }
    else
        return FsmMode::STOP;
}

/**
 * @brief 运行FSM状态（循环主程序）
 *
 */
void FsmStop::run(Mat &img)
{
    if (!params->config.stop) // 该模式未启用
        return;

    polyRoad.clear();
    polyCar.clear();

    switch (step)
    {
    case Step::NONE: // AI未识别
    {
        for (int i = 0; i < params->results.size(); i++)
        {
            if (params->results[i].type == LABEL_ICAR && !params->ctrl.parking) // 障碍物：智能车
            {
                overlap = getRoadCarPloy(params->results[i]); // 计算多边形重合度
                if (overlap >= params->config.overlap)        // 重合度判断
                    countRec++;
                else if (params->track->pointsEdgeLeft.size() < ROWSIMAGE / 5 || params->track->pointsEdgeRight.size() < ROWSIMAGE / 5)
                    countRec++;
                else if (params->track->pointsEdgeLeft[0].x < (params->results[i].y + params->results[i].height / 2) ||
                         params->track->pointsEdgeRight[0].x < (params->results[i].y + params->results[i].height / 2))
                    countRec++;
                break;
            }
            else if (params->results[i].type == LABEL_GATE) // 障碍物：道闸
            {
                countRec++;
                break;
            }
        }

        if (countRec > 2)
            setStep(Step::ENABLE); // 设置新状态

        if (countRec > 0) // 识别AI标志后开始场次计数
        {
            countSes++;
            if (countSes > 4)
                setStep(Step::NONE);
        }
        break;
    }

    case Step::ENABLE: // 场景使能
    {
        countSes++; // 场次计数器
        timeout++;
        for (int i = 0; i < params->results.size(); i++)
        {
            if (params->results[i].type == LABEL_ICAR && !params->ctrl.parking) // 障碍物：智能车
            {
                countSes = 0;
                overlap = getRoadCarPloy(params->results[i]); // 计算多边形重合度
                if ((params->results[i].y + params->results[i].height) > ROWSIMAGE * 0.3 &&
                    overlap >= params->config.overlap) // 停车距离计算
                {
                    countRec++;
                    timeout = 0;
                    break;
                }
                else if (params->track->pointsEdgeLeft.size() < ROWSIMAGE / 5 || params->track->pointsEdgeRight.size() < ROWSIMAGE / 5)
                {
                    timeout = 0;
                    countRec++;
                }
                else if (params->track->pointsEdgeLeft[0].x < (params->results[i].y + params->results[i].height / 2) ||
                         params->track->pointsEdgeRight[0].x < (params->results[i].y + params->results[i].height / 2))
                {
                    countRec++;
                    timeout = 0;
                    break;
                }
            }
            else if (params->results[i].type == LABEL_GATE) // 障碍物：道闸
            {
                countSes = 0;
                timeout = 0;
                //printf("只看到道闸\n");
                if(inpark_falg && (params->results[i].y + params->results[i].height) > ROWSIMAGE * params->config.down_fork_ratio)
                {
                    //printf("1道闸%d\n %f\n",(params->results[i].y + params->results[i].height),ROWSIMAGE * params->config.down_fork_ratio);
                    printf("stop看到道闸1\n");
                    countRec++;
                    params->ctrl.stop = true; // 停车标志
                    break;
                }
                else if (!inpark_falg && (params->results[i].y + params->results[i].height) > ROWSIMAGE * params->config.up_fork_ratio) // 停车距离计算
                {
                    printf("stop看到道闸\n");
                    countRec++;
                    params->ctrl.stop = true; // 停车标志
                    TRACKOUT_time = 0;
                    TRACKOUT_countRes = 0;
                    break;
                }
                break;
            }

        }
        if (countRec >= 1)
            setStep(Step::STOP); // 设置新状态
        if (countSes >= 10 || timeout > 50)
            setStep(Step::NONE); // 设置新状态
        break;
    }

    case Step::STOP: // 停车
    {
        static int count_last = 0;
        params->ctrl.stop = true; // 停车标志
        if(count_last >= 1)
        {
            count_last = 0;
        }
        else
        {
            countSes++;               // 场次计数器
        }
        for (int i = 0; i < params->results.size(); i++)
        {
            /*if (params->results[i].type == LABEL_ICAR && !params->ctrl.parking) // 障碍物：智能车
            {
                overlap = getRoadCarPloy(params->results[i]); // 计算多边形重合度
                if (overlap >= params->config.overlap)
                    countSes = 0;
                else if (params->track->pointsEdgeLeft.size() < ROWSIMAGE / 5 || params->track->pointsEdgeRight.size() < ROWSIMAGE / 5)
                    countSes = 0;
                else if (params->track->pointsEdgeLeft[0].x < (params->results[i].y + params->results[i].height / 2) ||
                         params->track->pointsEdgeRight[0].x < (params->results[i].y + params->results[i].height / 2))
                    countSes = 0;
                break;
            }*/
            // if(i==0)printf("------------------------------------------------\n");
            // if (params->results[i].type == LABEL_GATE)printf("道闸\n");
            // if (params->results[i].type == LABEL_STOP)printf("STOP\n");
            // if (params->results[i].type == LABEL_LEFT)printf("LEFT\n");

            if (params->results[i].type == LABEL_GATE) // 障碍物：道闸
            {
                printf("道闸清0\n");
                TRACKOUT_time = 0;
                TRACKOUT_countRes = 0;
                countSes = 0;
                count_last++;
                break;
            }
        }
        if(params->ctrl.stop == false)printf("false\n");
        printf("count%d\n",countSes);
        if (countSes >= 15)//20
        {
            //inpark_falg = false;
            printf("stop超时\n");
            setStep(Step::NONE); // 设置新状态
            params->ctrl.stop = false;
            // exit_ku_flag=false;
            if(!inpark_falg)
            {
                second_daoza_flag= true;
            }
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
void FsmStop::show(Mat &img)
{
    if (params->mode != FsmMode::STOP)
        return;

    putText(img, "[7] Stop", Point(COLSIMAGE / 2 - 50, 20),
            cv::FONT_HERSHEY_TRIPLEX, 0.5, cv::Scalar(0, 255, 0), 0.5);

    switch (step)
    {
    case Step::ENABLE: // 场景使能
        putText(img, "[7] STOP - ENABLE", Point(100, 50), cv::FONT_HERSHEY_TRIPLEX, 0.5, cv::Scalar(0, 0, 255), 0.5);
        break;

    case Step::STOP: // 停车
        putText(img, "[7] STOP - STOPING", Point(100, 50), cv::FONT_HERSHEY_TRIPLEX, 0.5, cv::Scalar(0, 0, 255), 0.5);
        break;
    }

    if (polyRoad.size() > 0 && polyCar.size() > 0)
    {
        drawPolygon(img, polyRoad, false, true); // 绘制赛道多边形
        drawPolygon(img, polyCar, false, true);  // 绘制车辆多边形

        putText(img, "Overlap:" + doble2String(overlap, 2),
                Point(100, ROWSIMAGE - 60), FONT_HERSHEY_TRIPLEX, 0.5,
                Scalar(0, 0, 255), 0.5);
    }
}

/**
 * @brief 计算多边形重合度
 *
 * @param track
 * @param result
 */
double FsmStop::getRoadCarPloy(PredictResult result)
{
    if (params->track->pointsEdgeLeft.size() < ROWSIMAGE / 5 && params->track->pointsEdgeRight.size() < ROWSIMAGE / 5)
        return 0.0;

    // 添加赛道多边形轮廓
    PointX ppoliy;
    if (params->track->pointsEdgeLeft.size() < 5 && params->track->pointsEdgeRight.size() > 5) // 右单边
    {
        // [1]左上点
        ppoliy.x = params->track->pointsEdgeRight[params->track->pointsEdgeRight.size() - 1].x;
        ppoliy.y = 1;
        polyRoad.push_back(cv::Point(ppoliy.y, ppoliy.x)); // 1
        // [2]左下点
        ppoliy.x = params->track->pointsEdgeRight[0].x;
        ppoliy.y = 1;
        polyRoad.push_back(cv::Point(ppoliy.y, ppoliy.x)); // 2
    }
    else
    {
        // [1]左上点
        ppoliy = params->track->pointsEdgeLeft[params->track->pointsEdgeLeft.size() - 1];
        polyRoad.push_back(cv::Point(ppoliy.y, ppoliy.x)); // 1
        ppoliy = params->track->pointsEdgeLeft[params->track->pointsEdgeLeft.size() * 0.8];
        polyRoad.push_back(cv::Point(ppoliy.y, ppoliy.x)); // 1
        ppoliy = params->track->pointsEdgeLeft[params->track->pointsEdgeLeft.size() * 0.6];
        polyRoad.push_back(cv::Point(ppoliy.y, ppoliy.x)); // 1
        ppoliy = params->track->pointsEdgeLeft[params->track->pointsEdgeLeft.size() * 0.4];
        polyRoad.push_back(cv::Point(ppoliy.y, ppoliy.x)); // 1
        ppoliy = params->track->pointsEdgeLeft[params->track->pointsEdgeLeft.size() * 0.2];
        polyRoad.push_back(cv::Point(ppoliy.y, ppoliy.x)); // 1
        // [2]左下点
        ppoliy = params->track->pointsEdgeLeft[0];
        polyRoad.push_back(cv::Point(ppoliy.y, ppoliy.x)); // 2
    }

    if (params->track->pointsEdgeLeft.size() > 5 && params->track->pointsEdgeRight.size() < 5) // 左单边
    {
        //[3] 右下点
        ppoliy.x = params->track->pointsEdgeLeft[0].x;
        ppoliy.y = COLSIMAGE - 1;

        //[4] 右上点
        ppoliy.x = params->track->pointsEdgeLeft[params->track->pointsEdgeLeft.size() - 1].x;
        ppoliy.y = COLSIMAGE - 1;
    }
    else
    {
        //[3] 右下点
        ppoliy = params->track->pointsEdgeRight[0];
        polyRoad.push_back(cv::Point(ppoliy.y, ppoliy.x));
        ppoliy = params->track->pointsEdgeRight[params->track->pointsEdgeRight.size() * 0.2];
        polyRoad.push_back(cv::Point(ppoliy.y, ppoliy.x));
        ppoliy = params->track->pointsEdgeRight[params->track->pointsEdgeRight.size() * 0.4];
        polyRoad.push_back(cv::Point(ppoliy.y, ppoliy.x));
        ppoliy = params->track->pointsEdgeRight[params->track->pointsEdgeRight.size() * 0.6];
        polyRoad.push_back(cv::Point(ppoliy.y, ppoliy.x));
        ppoliy = params->track->pointsEdgeRight[params->track->pointsEdgeRight.size() * 0.8];
        polyRoad.push_back(cv::Point(ppoliy.y, ppoliy.x));
        //[4] 右上点
        ppoliy = params->track->pointsEdgeRight[params->track->pointsEdgeRight.size() - 1];
        polyRoad.push_back(cv::Point(ppoliy.y, ppoliy.x));
    }

    // 添加车辆多边形轮廓
    polyCar.push_back(cv::Point(result.x, result.y));
    polyCar.push_back(cv::Point(result.x, result.y + result.height));
    polyCar.push_back(cv::Point(result.x + result.width, result.y + result.height));
    polyCar.push_back(cv::Point(result.x + result.width, result.y));

    return getOverlapArea(polyRoad, polyCar); // 计算多边形重合度
}

/**
 * @brief 计算两个多边形图形的面积重叠度
 *
 * @param polyA 多边形顶点
 * @param polyB
 * @return double [0,1]
 */
double FsmStop::getOverlapArea(const std::vector<cv::Point> &polyA, const std::vector<cv::Point> &polyB)
{
    // 创建两个多边形的掩模
    cv::Mat maskA = cv::Mat::zeros(500, 500, CV_8UC1);
    cv::Mat maskB = cv::Mat::zeros(500, 500, CV_8UC1); // 智能车

    // 填充多边形
    cv::fillConvexPoly(maskA, polyA, cv::Scalar(255));
    cv::fillConvexPoly(maskB, polyB, cv::Scalar(255));

    // 计算交集
    cv::Mat intersection;
    cv::bitwise_and(maskA, maskB, intersection);

    // 计算交集的面积
    double areaB = cv::countNonZero(maskB);
    double areaAnd = cv::countNonZero(intersection);

    // 计算重合度
    double overlap = (areaB > 0) ? (areaAnd / areaB) : 0;

    return overlap;
}

/**
 * @brief 绘制多边形
 *
 * @param img
 * @param poly 多边形点集
 * @param fill  填充
 * @param close 封闭图形
 */
void FsmStop::drawPolygon(Mat img, vector<Point> poly, bool fill, bool close)
{
    vector<vector<Point>> contours;
    contours.push_back(poly);

    if (fill)
        fillPoly(img, contours, Scalar(255, 255, 255), 8);
    else
        polylines(img, poly, close, Scalar(255, 255, 255), 2, 8);
}

/**
 * @brief 设置新状态
 *
 * @param step
 */
void FsmStop::setStep(Step st)
{
    step = st;
    countRec = 0; // AI场景识别计数器
    countSes = 0; // 场次计数器
    timeout = 0;  // 超时计数器
}