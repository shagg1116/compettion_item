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
 * @file busy.hpp
 * @author Leo (leo@saishukeji.com)
 * @brief 避障（施工区）控制
 * @version 0.1
 * @date 2025-05-12
 *
 * @copyright Copyright (c) 2025
 *
 */

#include "fsm/fsm.hpp"
extern bool enable_CONE;//我写的防止误触发FORK
extern bool is_person;
struct PredictResult_my//一个结构体，用于存储目标检测结果的结构
  {
      int type;          // ID
      std::string label; // 标签
      float score;       // 置信度
      int x;             // 坐标
      int y;             // 坐标
      int width;         // 尺寸
      int height;        // 尺寸
  };
  vector<PredictResult_my> hsv_find_yellow_cones(const cv::Mat& image);
  vector<PredictResult_my> hsv_find_red_purple_people(const Mat& image,int filter_hsv_people_less_than_area);
/**
 * @brief 避障（施工区）控制
 *
 */
class FsmBusy : public FSMState
{
public:
  vector<PredictResult_my>   yellow_cones;
  vector<PredictResult_my> people_predicts;
  FsmBusy(std::shared_ptr<Params> par);
  ~FsmBusy();
  void run(Mat &img);
  void show(Mat &img);
  FsmMode getMode();
  bool slowing = false; // 减速使能

private:
  bool enable = false;     // 场景检测使能标志
  int corss_count = 0;     //
  int corss_timeout = 0;
  int countRec = 0;        // AI场景识别计数器
  int countSes = 0;        // 场次计数器
  int timeout = 0;         // 超时计数器
  PredictResult resultObs; // 避障目标锥桶
  void curtailTracking(bool left);
};
