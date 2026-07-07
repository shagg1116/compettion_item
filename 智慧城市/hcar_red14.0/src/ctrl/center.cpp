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
 * @file center.cpp
 * @author Leo (leo@saishukeji.com)
 * @brief 车辆图像控制中心计算
 * @version 0.1
 * @date 2025-07-14
 *
 * @copyright Copyright (c) 2025
 *
 */

#include "ctrl/center.hpp"

using namespace cv;
using namespace std;


#define PI 3.141593

int clip(int x, int low, int up)
{
    // 如果x大于up，则返回up；如果x小于low，则返回low；否则返回x
    return x > up ? up : x < low ? low
                                 : x;
}
/**
 * @brief 控制中心计算
 *
 * @param params
 */
void Center::fitting(shared_ptr<Params> &params, int calstartline)
{
    sigmaCenter = 0;
    params->ctrl.center = COLSIMAGE / 2; // 控制中心                                            // 用于存储目标索引和速度目标索引
    if (!params->ctrl.fitting)           // 除停车场特殊绘制
    {
        params->ctrl.centerEdge.clear();
        vector<PointX> v_center(4); // 三阶贝塞尔曲线  一个大小为4的PointX向量，用于存储三阶贝塞尔曲线的四个控制点。
        style = "STRIGHT";

        // 边缘斜率重计算（边缘修正之后）
        //标准差小 → 斜率变化平稳 → 边缘平滑规整     标准差大 → 斜率波动剧烈 → 边缘崎岖或不稳定
        params->track->stdevLeft = params->track->stdevEdgeCal(params->track->pointsEdgeLeft, ROWSIMAGE);
        params->track->stdevRight = params->track->stdevEdgeCal(params->track->pointsEdgeRight, ROWSIMAGE);

        if (params->track->pointsEdgeLeft.size() > 4 && params->track->pointsEdgeRight.size() > 4) // 通过双边缘有效点的差来判断赛道类型
        {
            v_center[0] = {
                (params->track->pointsEdgeLeft[0].x + params->track->pointsEdgeRight[0].x) / 2,
                (params->track->pointsEdgeLeft[0].y + params->track->pointsEdgeRight[0].y) / 2 +5};

            v_center[1] = {
                (params->track->pointsEdgeLeft[params->track->pointsEdgeLeft.size() / 3].x +
                 params->track->pointsEdgeRight[params->track->pointsEdgeRight.size() / 3].x) /
                    2,
                (params->track->pointsEdgeLeft[params->track->pointsEdgeLeft.size() / 3].y +
                 params->track->pointsEdgeRight[params->track->pointsEdgeRight.size() / 3].y) /
                    2 + 5};

            v_center[2] = {
                (params->track->pointsEdgeLeft[params->track->pointsEdgeLeft.size() * 2 / 3].x +
                 params->track->pointsEdgeRight[params->track->pointsEdgeRight.size() * 2 / 3].x) /
                    2 ,
                (params->track->pointsEdgeLeft[params->track->pointsEdgeLeft.size() * 2 / 3].y +
                 params->track->pointsEdgeRight[params->track->pointsEdgeRight.size() * 2 / 3].y) /
                    2 + 5};

            v_center[3] = {
                (params->track->pointsEdgeLeft[params->track->pointsEdgeLeft.size() * 0.9].x +
                 params->track->pointsEdgeRight[params->track->pointsEdgeRight.size() * 0.9].x) /
                    2,
                (params->track->pointsEdgeLeft[params->track->pointsEdgeLeft.size() * 0.9].y +
                 params->track->pointsEdgeRight[params->track->pointsEdgeRight.size() * 0.9].y) /
                    2 + 5};

            params->ctrl.centerEdge = Bezier(0.03, v_center);
            style = "STRIGHT";
        }
        // 左单边
        else if ((params->track->pointsEdgeLeft.size() > 0 && params->track->pointsEdgeRight.size() <= 4) ||
                 (params->track->pointsEdgeLeft.size() > 0 && params->track->pointsEdgeRight.size() > 0 &&
                  params->track->pointsEdgeLeft[0].x - params->track->pointsEdgeRight[0].x > ROWSIMAGE / 2))//左边比右边低
        {
            style = "RIGHT";
            params->ctrl.centerEdge = centerCompute(params->track->pointsEdgeLeft, 0);
        }
        // 右单边
        else if ((params->track->pointsEdgeRight.size() > 0 && params->track->pointsEdgeLeft.size() <= 4) ||
                 (params->track->pointsEdgeRight.size() > 0 && params->track->pointsEdgeLeft.size() > 0 &&
                  params->track->pointsEdgeRight[0].x - params->track->pointsEdgeLeft[0].x > ROWSIMAGE / 2))
        {
            style = "LEFT";
            params->ctrl.centerEdge = centerCompute(params->track->pointsEdgeRight, 1);
        }
        else if (params->track->pointsEdgeLeft.size() > 4 && params->track->pointsEdgeRight.size() == 0) // 左单边
        {
            v_center[0] = {params->track->pointsEdgeLeft[0].x, (params->track->pointsEdgeLeft[0].y + COLSIMAGE - 1) / 2};

            v_center[1] = {params->track->pointsEdgeLeft[params->track->pointsEdgeLeft.size() / 3].x,
                           (params->track->pointsEdgeLeft[params->track->pointsEdgeLeft.size() / 3].y + COLSIMAGE - 1) / 2};

            v_center[2] = {
                params->track->pointsEdgeLeft[params->track->pointsEdgeLeft.size() * 2 / 3].x,
                (params->track->pointsEdgeLeft[params->track->pointsEdgeLeft.size() * 2 / 3].y + COLSIMAGE - 1) / 2};

            v_center[3] = {params->track->pointsEdgeLeft[params->track->pointsEdgeLeft.size() - 1].x,
                           (params->track->pointsEdgeLeft[params->track->pointsEdgeLeft.size() - 1].y + COLSIMAGE - 1) / 2};

            params->ctrl.centerEdge = Bezier(0.02, v_center);
            style = "RIGHT";
        }
        else if (params->track->pointsEdgeLeft.size() == 0 &&
                 params->track->pointsEdgeRight.size() > 4) // 右单边
        {
            v_center[0] = {params->track->pointsEdgeRight[0].x, params->track->pointsEdgeRight[0].y / 2};

            v_center[1] = {params->track->pointsEdgeRight[params->track->pointsEdgeRight.size() / 3].x,
                           params->track->pointsEdgeRight[params->track->pointsEdgeRight.size() / 3].y / 2};

            v_center[2] = {
                params->track->pointsEdgeRight[params->track->pointsEdgeRight.size() * 2 / 3].x,
                params->track->pointsEdgeRight[params->track->pointsEdgeRight.size() * 2 / 3].y / 2};

            v_center[3] = {params->track->pointsEdgeRight[params->track->pointsEdgeRight.size() - 1].x,
                           params->track->pointsEdgeRight[params->track->pointsEdgeRight.size() - 1].y / 2};

            params->ctrl.centerEdge = Bezier(0.02, v_center);
            style = "LEFT";
        }
    }

    if(params->mode == FsmMode::SLOW)
    {
        params->ctrl.aim_idx = clip(round(0.3/ params->config.using_resample_dist), 0, params->ctrl.centerEdge.size() - 1);
    }
    else
    {
        params->ctrl.aim_idx = clip(round(params->config.aim_distance / params->config.using_resample_dist), 0, params->ctrl.centerEdge.size() - 1); // 跟随点  将 实际跟随距离 转换成 中心线点的索引偏移量 将计算出来的目标索引限制在 [0, centerEdge.size() - 1]
    }
    // params->ctrl.speed_aim_idx = clip(round(0.8 / params->config.using_resample_dist), 0, params->ctrl.centerEdge.size() - 1);    // 跟随点

    if (params->ctrl.centerEdge.size() > 10 && params->ctrl.aim_idx < params->ctrl.centerEdge.size() - 5)    //有足够的中线点时，执行“渐进式关键点 + 斜率分析弯道检测 + 控制中心计算”
    {
        // 使用渐进式关键点判断转弯
        float max_curvature = 0;
        int key_points[] = {0, params->ctrl.aim_idx/ 2, params->ctrl.aim_idx, min(params->ctrl.aim_idx + 3, (int)params->ctrl.centerEdge.size() - 1),
                            min(params->ctrl.aim_idx + 6, (int)params->ctrl.centerEdge.size() - 1)};
        int num_points = 5;

        // 检查每相邻三个关键点形成的角度
        for (int i = 0; i < num_points - 2; i++)
        {
            int idx1 = key_points[i];
            int idx2 = key_points[i + 1];
            int idx3 = key_points[i + 2];

            // 确保索引有效
            if (idx3 >= params->ctrl.centerEdge.size())
                break;

            float dx1 = params->ctrl.centerEdge[idx2].y - params->ctrl.centerEdge[idx1].y;
            float dy1 = params->ctrl.centerEdge[idx2].x - params->ctrl.centerEdge[idx1].x;
            float dx2 = params->ctrl.centerEdge[idx3].y - params->ctrl.centerEdge[idx2].y;
            float dy2 = params->ctrl.centerEdge[idx3].x - params->ctrl.centerEdge[idx2].x;

            float angle1 = atan2(dy1, dx1);
            float angle2 = atan2(dy2, dx2);
            float angle_diff = abs(angle2 - angle1);

            if (angle_diff > PI)
                angle_diff = 2 * PI - angle_diff;

            max_curvature = max(max_curvature, angle_diff);
        }
        //printf("前瞻点%f\n",max_curvature);
        float curvature_threshold = params->ctrl.Curve_threshold; // 关键点判断阈值，降低为更敏感，更容易认为是弯道
        if (max_curvature > curvature_threshold)
        {
            // 动态调整步数，转弯越急调整越多
            int advance_steps = min(6, (int)(max_curvature / curvature_threshold * 6)); // 第一个参数是最大步数，第二个参数是根据曲率动态调整的步数，*2为放大系数
            // int advance_steps = Advance_points;//顺时针为10，逆时针为14
            //params->ctrl.aim_idx = min(params->ctrl.aim_idx + advance_steps, (int)params->ctrl.centerEdge.size() - 1);
            //printf("触发前瞻点%d----%d\n",params->ctrl.aim_idx,advance_steps);
            //if(params->ctrl.aim_idx <= 1){params->ctrl.aim_idx = 1;}
        }

        // 加权控制中心计算
        int controlNum = 1;
        float down_weight = 1.0;
        float up_weight = 1.0;
        if(params->mode == FsmMode::CURVE)
        {
            up_weight   = params->config.up_weight_curve;
            down_weight = params->config.down_weight_curve;
        }
        else if(params->mode == FsmMode::BUSY)
        {
            up_weight   = params->config.up_weight_busy;
            down_weight = params->config.down_weight_busy;
        }
        else
        {
            up_weight   = 1.0;
            down_weight = 1.0;
        }

        //printf("up_weight:%f\n",up_weight);
       

        for (auto p : params->ctrl.centerEdge)
        {
            if (p.x < ROWSIMAGE / 2)
            {
                controlNum += (ROWSIMAGE / 2)* up_weight;
                params->ctrl.center += p.y * (ROWSIMAGE / 2)* up_weight;
            }
            else
            {
                controlNum += (ROWSIMAGE - p.x)* down_weight;
                params->ctrl.center += p.y * (ROWSIMAGE - p.x)* down_weight;
            }
        }
        if (controlNum > 1)
        {
            params->ctrl.center = params->ctrl.center / controlNum;
        }

        if (params->ctrl.center > COLSIMAGE)
            params->ctrl.center = COLSIMAGE;
        else if (params->ctrl.center < 0)
            params->ctrl.center = 0;
        //params->ctrl.speed_aim_idx = clip(round(1.0 / params->config.using_resample_dist), 0, params->ctrl.centerEdge.size() - 1);
        //params->ctrl.center = params->ctrl.centerEdge[params->ctrl.speed_aim_idx].y;
    }
    else
    {
        PointX pp;
        for (int i = 0; i < params->track->pointsEdgeLeft.size(); i++)
        {
            pp.x = params->track->pointsEdgeLeft[i].x;
            pp.y = (params->track->pointsEdgeLeft[i].y + params->track->pointsEdgeRight[i].y) / 2;
            params->ctrl.centerEdge.push_back(pp);
        }
        // 加权控制中心计算
        int controlNum = 1;
        for (auto p : params->ctrl.centerEdge)
        {
            if (p.x < ROWSIMAGE / 2)
            {
                controlNum += ROWSIMAGE / 2;
                params->ctrl.center += p.y * ROWSIMAGE / 2;
            }
            else
            {
                controlNum += (ROWSIMAGE - p.x);
                params->ctrl.center += p.y * (ROWSIMAGE - p.x);
            }
        }
        if (controlNum > 1)
        {
            params->ctrl.center = params->ctrl.center / controlNum;
        }

        if (params->ctrl.center > COLSIMAGE)
            params->ctrl.center = COLSIMAGE;
        else if (params->ctrl.center < 0)
            params->ctrl.center = 0;
        //params->ctrl.speed_aim_idx = clip(round(1.0 / params->config.using_resample_dist), 0, params->ctrl.centerEdge.size() - 1);
        //params->ctrl.center = params->ctrl.centerEdge[params->ctrl.speed_aim_idx].y;
    }

    // 车辆冲出赛道检测
    if (!params->ctrl.parking)
        derailmentCheck(params->track->pointsEdgeLeft, params->track->pointsEdgeRight);
}

/**
 * @brief 显示赛道线识别结果
 *
 * @param img 需要叠加显示的图像
 */
void Center::drawImage(shared_ptr<Params> &params, Mat &img)
{
    // 赛道边缘绘制
    for (int i = 0; i < params->track->pointsEdgeLeft.size(); i++)
        circle(img, Point(params->track->pointsEdgeLeft[i].y, params->track->pointsEdgeLeft[i].x), 1, Scalar(0, 255, 0), -1); // 绿色点

    for (int i = 0; i < params->track->pointsEdgeRight.size(); i++)
        circle(img, Point(params->track->pointsEdgeRight[i].y, params->track->pointsEdgeRight[i].x), 1, Scalar(0, 255, 255), -1); // 黄色点

    // 绘制中心点集
    for (int i = 0; i < params->ctrl.centerEdge.size(); i++)
    {
        if (i == params->ctrl.aim_idx)
        circle(img, Point(params->ctrl.centerEdge[i].y, params->ctrl.centerEdge[i].x), 3, Scalar(0, 0, 255), -1);
        else
        circle(img, Point(params->ctrl.centerEdge[i].y, params->ctrl.centerEdge[i].x), 1, Scalar(0, 0, 255), -1);
    }

    // 绘制加权控制中心：方向
    Rect rect(params->ctrl.center, ROWSIMAGE - 20, 10, 20);
    rectangle(img, rect, Scalar(0, 0, 255), cv::FILLED);

    // 详细控制参数显示
    int dis = 20;
    string str;

    str = "Edge: " + doble2String(params->track->stdevLeft, 1) + " | " +
          doble2String(params->track->stdevRight, 1);
    putText(img, str, Point(COLSIMAGE - 100, 2 * dis), FONT_HERSHEY_PLAIN, 0.7, Scalar(0, 0, 255), 1); // 斜率：左|右

    putText(img, to_string(params->ctrl.center), Point(COLSIMAGE / 2 - 10, ROWSIMAGE - 40),
            FONT_HERSHEY_PLAIN, 1.2, Scalar(0, 0, 255), 1); // 中心

    // 绘制FSM状态
    showMode(img, params->mode);
}

/**
 * @brief 显示FSM状态
 *
 * @param img
 * @param mode
 */
void Center::showMode(Mat &img, FsmMode mode)
{
    std::string str = "", logo = "";
    switch (mode)
    {
    case FsmMode::FORK:
        str = "[Fork]";
        logo = "F";
        break;
    case FsmMode::PARK:
        str = "[Park]";
        logo = "P";
        break;
    case FsmMode::BUSY:
        str = "[Busy]";
        logo = "B";
        break;
    case FsmMode::SLOW:
        str = "[Slow]";
        logo = "S";
        break;
    case FsmMode::CURVE:
        str = "[Curve]";
        logo = "C";
        break;
    case FsmMode::FINE:
        str = "[Fine]";
        logo = "X";
        break;
    case FsmMode::STOP:
        str = "[Stop]";
        logo = "X";
        break;
    case FsmMode::CROSS:
        str = "[Cross]";
        logo = "X";
        break;
    }

    if (mode != FsmMode::NORMAL)
    {
        putText(img, str, Point(COLSIMAGE / 2 - 50, 20),
                cv::FONT_HERSHEY_TRIPLEX, 0.5, cv::Scalar(0, 255, 0), 0.5);
        //circle(img, Point(COLSIMAGE / 2, ROWSIMAGE / 2), 40, Scalar(40, 120, 250), -1);
        //putText(img, logo, Point(COLSIMAGE / 2 - 25, ROWSIMAGE / 2 + 27), FONT_HERSHEY_PLAIN, 5, Scalar(255, 255, 255), 3);
    }
    else
    {
        putText(img, "[Normal]", Point(COLSIMAGE / 2 - 50, 20), cv::FONT_HERSHEY_TRIPLEX, 0.5, cv::Scalar(0, 0, 255), 0.5);
    }
}

/**
 * @brief 搜索十字赛道突变行（左下）
 *
 * @param pointsEdgeLeft
 * @return uint16_t
 */
uint16_t Center::searchBreakLeftDown(vector<PointX> pointsEdgeLeft)
{
    uint16_t counter = 0;

    for (int i = 0; i < pointsEdgeLeft.size() - 10; i++)
    {
        if (pointsEdgeLeft[i].y >= 2)
        {
            counter++;
            if (counter > 3)
            {
                return i - 2;
            }
        }
        else
            counter = 0;
    }

    return 0;
}

/**
 * @brief 搜索十字赛道突变行（右下）
 *
 * @param pointsEdgeRight
 * @return uint16_t
 */
uint16_t Center::searchBreakRightDown(vector<PointX> pointsEdgeRight)
{
    uint16_t counter = 0;

    for (int i = 0; i < pointsEdgeRight.size() - 10; i++) // 寻找左边跳变点
    {
        if (pointsEdgeRight[i].y < COLSIMAGE - 2)
        {
            counter++;
            if (counter > 3)
            {
                return i - 2;
            }
        }
        else
            counter = 0;
    }

    return 0;
}

/**
 * @brief 赛道中心点计算：单边控制
 *
 * @param pointsEdge 赛道边缘点集
 * @param side 单边类型：左边0/右边1
 * @return vector<PointX>
 */
vector<PointX> Center:: centerCompute(vector<PointX> pointsEdge, int side)
{
    int step = 4;                    // 间隔尺度
    int offsetWidth = COLSIMAGE / 2; // 首行偏移量
    int offsetHeight = 0;            // 纵向偏移量

    vector<PointX> center; // 控制中心集合

    if (side == 0) // 左边缘
    {
        uint16_t counter = 0, rowStart = 0;
        for (int i = 0; i < pointsEdge.size(); i++) // 删除底部无效行
        {
            if (pointsEdge[i].y > 1)
            {
                counter++;
                if (counter > 2)
                {
                    rowStart = i - 2;
                    break;
                }
            }
            else
                counter = 0;
        }

        offsetHeight = pointsEdge[rowStart].x - pointsEdge[0].x;
        counter = 0;
        for (int i = rowStart; i < pointsEdge.size(); i += step)
        {
            int py = pointsEdge[i].y + offsetWidth;//160
            if (py > COLSIMAGE - 1)
            {
                counter++;
                if (counter > 2)
                    break;
            }
            else
            {
                counter = 0;
                center.emplace_back(pointsEdge[i].x - offsetHeight, py);
            }
        }
    }
    else if (side == 1) // 右边沿
    {
        uint16_t counter = 0, rowStart = 0;
        for (int i = 0; i < pointsEdge.size(); i++) // 删除底部无效行
        {
            if (pointsEdge[i].y < COLSIMAGE - 1)
            {
                counter++;
                if (counter > 2)
                {
                    rowStart = i - 2;
                    break;
                }
            }
            else
                counter = 0;
        }

        offsetHeight = pointsEdge[rowStart].x - pointsEdge[0].x;
        counter = 0;
        for (int i = rowStart; i < pointsEdge.size(); i += step)
        {
            int py = pointsEdge[i].y - offsetWidth;
            if (py < 1)
            {
                counter++;
                if (counter > 2)
                    break;
            }
            else
            {
                counter = 0;
                center.emplace_back(pointsEdge[i].x - offsetHeight, py);
            }
        }
    }

    return center;
    // return Bezier(0.2,center);
}

/**
 * @brief 车辆冲出赛道检测（保护车辆）
 *
 * @param pointsEdgeLeft
 * @param pointsEdgeRight
 * @return true
 * @return false
 */
void Center::derailmentCheck(vector<PointX> pointsEdgeLeft, vector<PointX> pointsEdgeRight)
{
    if (pointsEdgeLeft.size() < 30 && pointsEdgeRight.size() < 30) // 防止车辆冲出赛道
    {
        countOut++;
        timeout = 0;
        if (countOut > 20)
        {
            printf("-----> ICAR Outline!!! <-----\n");
            exit(0); // 程序退出
        }
    }
    else
    {
        timeout++;
        if (timeout > 50)
        {
            countOut = 0;
            timeout = 50;
        }
    }
}