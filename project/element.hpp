#pragma once

#include <opencv2/core.hpp>

class Element
{
private:

public:
    struct SidewalkInfo {
        bool detected = false;
        int blockCount = 0;
        int nearestRow = -1;
        double totalArea = 0.0;
    };

    enum class TrafficLightState {
        None,
        Red,
        Green,
    };

    // 内轮廓信息
    struct InnerResult {
        cv::Rect bbox;   // (x, y, w, h)
        double area;
    };

    // 一个圆形轮廓的结果
    struct CircleResult {
        double area;                 // 外轮廓面积
        double circularity;          // 圆度
        std::vector<InnerResult> inner_contours; // 内部的黑色轮廓
    };

    bool find_circle_and_inner_contours(
        cv::Mat& img,
        double min_area = 100.0,
        double circularity_thresh = 0.6,
        int inner_min_area = 20);

    bool findRed(
        cv::Mat &img, 
        double min_area = 10, 
        double max_area = 1000, 
        double circularity_thresh= 0.5);

    // 调试顺序建议：
    // 1. 先单独调 findRed()，确认红灯在你车的相机曝光下能稳定识别。
    // 2. 再调 detectTrafficLightState() 的绿色阈值，保证绿灯不会和赛道边线混淆。
    // 3. 最后再接入比赛状态机，不要一上来就边跑边调状态逻辑。
    TrafficLightState detectTrafficLightState(
        cv::Mat &img,
        int min_circles = 3,
        double min_area = 10,
        double max_area = 1000,
        double circularity_thresh = 0.5);

    SidewalkInfo analyzeSidewalk(
                    cv::Mat &frame,
                    double min_area = 10.0);

    bool findSidewalk(
                    cv::Mat &frame,
                    double min_area = 10.0);    

    // 起终点横线检测：
    // 建议在 showImg 打开时，把检测到的横线轮廓先画出来看，再决定是否调下面几个阈值。
    // 如果你现场赛道的线更宽/更亮，优先改 min_area 和宽高比，不要先改比赛状态机。
    bool findFinishLine(
        cv::Mat &frame,
        std::vector<int> &lLine,
        std::vector<int> &rLine,
        double min_area = 80.0);

    // 元素单项调试模式：
    // mode=1 人行道，mode=2 红灯，mode=3 绿灯，mode=4 终点线。
    // 返回的是已经可视化好的 BGR 调试图，方便直接上屏。
    cv::Mat makeDebugView(cv::Mat &frame,
                          int mode,
                          const std::vector<int> *lLine = nullptr,
                          const std::vector<int> *rLine = nullptr);

    std::vector<cv::Rect> crossRect;

    bool findCross1(cv::Mat &frame, 
                            std::vector<int> &lLine, 
                            std::vector<int> &rLine);
    
    void crossDeal1(std::vector<int> &mLine, int foresee);
};
