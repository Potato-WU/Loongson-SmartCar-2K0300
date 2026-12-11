#include "element.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>

#include <opencv2/opencv.hpp>

#include "global.h"

namespace {
cv::Scalar readScalarFromFiles(const std::string &hFile,
                               const std::string &sFile,
                               const std::string &vFile)
{
    return cv::Scalar(readDoubleFromFile(hFile),
                      readDoubleFromFile(sFile),
                      readDoubleFromFile(vFile));
}

int readIntConfigQuietLocal(const std::string &filename, int defaultValue, int minValue, int maxValue)
{
    std::ifstream file(filename);
    int value = defaultValue;
    if (file.is_open()) {
        file >> value;
        if (file.fail()) {
            value = defaultValue;
        }
    }
    return std::clamp(value, minValue, maxValue);
}

double readDoubleConfigQuietLocal(const std::string &filename, double defaultValue, double minValue, double maxValue)
{
    std::ifstream file(filename);
    double value = defaultValue;
    if (file.is_open()) {
        file >> value;
        if (file.fail()) {
            value = defaultValue;
        }
    }
    return std::clamp(value, minValue, maxValue);
}

int detectLightCircles(const cv::Mat &mask,
                       double min_area,
                       double max_area,
                       double circularity_thresh)
{
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(mask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

    int contourCount = 0;
    for (auto &cnt : contours) {
        double area = cv::contourArea(cnt);
        if (area < min_area || area > max_area) {
            continue;
        }

        double perimeter = cv::arcLength(cnt, true);
        if (perimeter < 1e-6) {
            continue;
        }

        double circularity = 4.0 * CV_PI * area / (perimeter * perimeter);
        if (circularity < circularity_thresh) {
            continue;
        }
        contourCount++;
    }
    return contourCount;
}

bool detectMergedRedBlob(const cv::Mat &mask)
{
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(mask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

    for (const auto &cnt : contours) {
        const double area = cv::contourArea(cnt);
        if (area < 30.0 || area > 1200.0) {
            continue;
        }

        const cv::Rect rect = cv::boundingRect(cnt);
        if (rect.height <= 0) {
            continue;
        }

        const double ratio = static_cast<double>(rect.width) / rect.height;
        const double fill = area / static_cast<double>(rect.width * rect.height);

        // 误识别偏多时，先把“单块兜底”收紧。
        // 这里只放行更像横向三灯粘连后的长块，避免把零散高亮红色直接判成红灯。
        if ((ratio >= 1.45 && fill >= 0.22 && area >= 70.0) ||
            (ratio >= 1.70 && area >= 180.0)) {
            return true;
        }
    }
    return false;
}

bool detectMergedGreenBlob(const cv::Mat &mask)
{
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(mask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

    for (const auto &cnt : contours) {
        const double area = cv::contourArea(cnt);
        if (area < 30.0 || area > 1200.0) {
            continue;
        }

        const cv::Rect rect = cv::boundingRect(cnt);
        if (rect.height <= 0) {
            continue;
        }

        const double ratio = static_cast<double>(rect.width) / rect.height;
        const double fill = area / static_cast<double>(rect.width * rect.height);

        if ((ratio >= 1.45 && fill >= 0.22 && area >= 70.0) ||
            (ratio >= 1.70 && area >= 180.0)) {
            return true;
        }
    }
    return false;
}

bool isLikelySingleHorizontalLine(const cv::Rect &rect, const cv::Size &roiSize)
{
    if (rect.width <= 0 || rect.height <= 0) {
        return false;
    }

    // 起点/终点更像一条横向白线：
    // 1. 很宽
    // 2. 很扁
    // 3. 在下半部里占比较大
    const double aspect = static_cast<double>(rect.width) / rect.height;
    return rect.width >= roiSize.width * 0.55 &&
           rect.height <= roiSize.height * 0.28 &&
           aspect >= 3.0;
}
}

/**
 * 两级轮廓分析：
 * 1. 找“圆形轮廓”（圆度筛选）
 * 2. 在圆形ROI内部再次找黑色连通轮廓
 *
 * @param img                输入图像 
 * @param min_area           外轮廓最小面积
 * @param circularity_thresh 圆度阈值 (0~1)
 * @param inner_min_area     内部黑色轮廓最小面积
 */
bool Element::find_circle_and_inner_contours(
    cv::Mat& img,
    double min_area,
    double circularity_thresh,
    int inner_min_area)
{
    std::vector<CircleResult> results;

    cv::Mat hsvImg, mask;
    cv::cvtColor(img, hsvImg, cv::COLOR_BGR2HSV);
    //  自己调整阈值
    inRange(hsvImg, cv::Scalar(0, 0, 81), cv::Scalar(179, 245, 255), mask);
    // 根据选取的阈值决定要不要取反
    // cv::bitwise_not(mask, mask);

    // =========================
    // Step 1: 找外轮廓（RETR_EXTERNAL 只取最外层）
    // =========================
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(mask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

    for (const auto& cnt : contours)
    {
        double area = cv::contourArea(cnt);
        if (area < min_area)
            continue;

        double perimeter = cv::arcLength(cnt, true);
        if (perimeter < 1e-6)
            continue;

        double circularity = 4.0 * CV_PI * area / (perimeter * perimeter);
        if (circularity < circularity_thresh)
            continue;

        // =========================
        // Step 2: 生成仅包含当前轮廓的 ROI mask
        // =========================
        cv::Mat mask1 = cv::Mat::zeros(mask.size(), CV_8UC1);
        cv::drawContours(mask1, std::vector<std::vector<cv::Point>>{cnt}, -1, cv::Scalar(255), cv::FILLED);

        // 提取 ROI 区域的原图（圆形内部）
        cv::Mat roi;
        cv::bitwise_and(mask, mask, roi, mask1);

        // =========================
        // Step 3: 在 ROI 内找“黑色轮廓”
        // =========================
        // 取反：圆形内部的黑色孔洞变成白色
        cv::Mat roi_inv;
        cv::bitwise_not(roi, roi_inv, mask1);

        // 现在 roi_inv 中的白色区域就是原图中圆形内部的黑色孔洞
        std::vector<std::vector<cv::Point>> inner_contours;
        cv::findContours(roi_inv, inner_contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

        CircleResult circle_result;
        circle_result.area = area;
        circle_result.circularity = circularity;

        for (const auto& icnt : inner_contours)
        {
            double iarea = cv::contourArea(icnt);
            if (iarea < inner_min_area)
                continue;

            cv::Rect bbox = cv::boundingRect(icnt);
            circle_result.inner_contours.push_back({ bbox, iarea });
        }

        results.push_back(circle_result);
    }
    if (results.size() == 1) {
        // std::cout << "直行标志" << std::endl;
        return true;
    } else {
        return false;
    }
}

bool Element::findRed(cv::Mat &img, 
                     double min_area, 
                     double max_area, 
                     double circularity_thresh)
{
    cv::Mat hsvImg, mask;
    cv::cvtColor(img, hsvImg, cv::COLOR_BGR2HSV);

    // 定义红色的HSV范围（可能需要根据实际情况调整）
    cv::Scalar lowerRed(121, 180, 156);
    cv::Scalar upperRed(180, 224, 226);
    inRange(hsvImg, lowerRed, upperRed, mask);

    cv::Mat kernel = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(3, 3));
    cv::morphologyEx(mask, mask, cv::MORPH_CLOSE, kernel);

    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(mask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

    int contourCount = 0;
    std::vector<std::vector<cv::Point>> redCnt;
    for (auto &cnt : contours) {
        double area = cv::contourArea(cnt);
        if (area < min_area || area > max_area) continue; // 去噪声

        double perimeter = cv::arcLength(cnt, true);
        if (perimeter < 1e-6)
            continue;

        double circularity = 4.0 * CV_PI * area / (perimeter * perimeter);
        if (circularity < circularity_thresh)
            continue;

        redCnt.push_back(cnt);
        contourCount++;
    }
    if (contourCount == 3){
        return true;
    }
    return false;
}

Element::TrafficLightState Element::detectTrafficLightState(cv::Mat &img,
                                                            int min_circles,
                                                            double min_area,
                                                            double max_area,
                                                            double circularity_thresh)
{
    cv::Mat hsvImg;
    cv::cvtColor(img, hsvImg, cv::COLOR_BGR2HSV);

    // 调试顺序：
    // 1. 先打印 redCount / greenCount，看哪一路稳定。
    // 2. 再微调 HSV 阈值，不要先改 min_circles。
    // 3. 最后才改状态机的连续帧门限。
    cv::Mat redMask;
    cv::inRange(hsvImg,
                readScalarFromFiles(red_h_min_file, red_s_min_file, red_v_min_file),
                readScalarFromFiles(red_h_max_file, red_s_max_file, red_v_max_file),
                redMask);

    cv::Mat greenMask;
    cv::inRange(hsvImg,
                readScalarFromFiles(green_h_min_file, green_s_min_file, green_v_min_file),
                readScalarFromFiles(green_h_max_file, green_s_max_file, green_v_max_file),
                greenMask);

    cv::Mat kernel = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(3, 3));

    // 你现场这套红绿灯在缩放后本来就是三个很小的亮点。
    // 用 close 容易把三个点粘成一条，最后圆形个数永远数不够。
    // 这里改成 open，优先去掉毛刺并保留灯珠之间的分离。
    cv::morphologyEx(redMask, redMask, cv::MORPH_OPEN, kernel);
    cv::morphologyEx(greenMask, greenMask, cv::MORPH_OPEN, kernel);

    const int redCount = detectLightCircles(redMask, min_area, max_area, circularity_thresh);
    const int greenCount = detectLightCircles(greenMask, min_area, max_area, circularity_thresh);

    const int effective_min_circles = 2;

    if (redCount >= effective_min_circles || detectMergedRedBlob(redMask)) {
        return TrafficLightState::Red;
    }
    if (greenCount >= effective_min_circles || detectMergedGreenBlob(greenMask)) {
        return TrafficLightState::Green;
    }
    return TrafficLightState::None;
}

bool Element::findSidewalk(cv::Mat &frame,
                            double min_area)
{
    return analyzeSidewalk(frame, min_area).detected;
}

Element::SidewalkInfo Element::analyzeSidewalk(cv::Mat &frame,
                            double min_area)
{
    SidewalkInfo info;

    if (frame.empty()) return info;

    const int roiStartRow = frame.rows / 2;
    const cv::Rect roiRect(0, roiStartRow, frame.cols, frame.rows - roiStartRow);
    cv::Mat detectRoi = frame(roiRect);

    cv::Mat hsvImage;
    cvtColor(detectRoi, hsvImage, cv::COLOR_BGR2HSV);

    cv::Scalar lowerWhite = readScalarFromFiles(sidewalk_h_min_file, sidewalk_s_min_file, sidewalk_v_min_file);
    cv::Scalar upperWhite = readScalarFromFiles(sidewalk_h_max_file, sidewalk_s_max_file, sidewalk_v_max_file);

    // 创建白色区域的掩膜
    cv::Mat whiteMask;
    inRange(hsvImage, lowerWhite, upperWhite, whiteMask);

    cv::Mat kernel = getStructuringElement(cv::MORPH_RECT, cv::Size(2, 2));
    morphologyEx(whiteMask, whiteMask, cv::MORPH_OPEN, kernel);
    morphologyEx(whiteMask, whiteMask, cv::MORPH_CLOSE, kernel);

    std::vector<std::vector<cv::Point>> contours;
    std::vector<cv::Vec4i> hierarchy;
    findContours(whiteMask, contours, hierarchy, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

    int whiteBlockCount = 0;
    cv::Rect maxRect;
    double maxArea = 0.0;

    for (size_t i = 0; i < contours.size(); i++) {
        double area = contourArea(contours[i]);
        if (area <= min_area) {
            continue;
        }

        const cv::Rect rect = boundingRect(contours[i]);
        if (rect.width <= 0 || rect.height <= 0) {
            continue;
        }

        whiteBlockCount++;
        info.totalArea += area;

        if (area > maxArea) {
            maxArea = area;
            maxRect = rect;
        }
    }

    if (maxArea > 0.0) {
        info.nearestRow = roiStartRow + maxRect.y + maxRect.height / 2;
    }

    info.blockCount = whiteBlockCount;
    const bool looksLikeStartLine = (maxArea > 0.0) && isLikelySingleHorizontalLine(maxRect, detectRoi.size());
    info.detected = (whiteBlockCount >= 5) && !looksLikeStartLine;
    return info;
}

bool Element::findCross1(cv::Mat &frame, 
                         std::vector<int> &lLine, 
                         std::vector<int> &rLine)
{
    if (frame.empty()) return false;

    cv::Mat hsvImage;
    cvtColor(frame, hsvImage, cv::COLOR_BGR2HSV);

    // 定义黄色的HSV范围（可能需要根据实际情况调整）
    cv::Scalar lowerYellow(20, 26, 110);
    cv::Scalar upperYellow(80, 196, 255);
    // 创建黄色区域的掩膜
    cv::Mat yellowMask;
    inRange(hsvImage, lowerYellow, upperYellow, yellowMask);

    cv::Mat kernel = getStructuringElement(cv::MORPH_RECT, cv::Size(2, 2));
    morphologyEx(yellowMask, yellowMask, cv::MORPH_OPEN, kernel);
    morphologyEx(yellowMask, yellowMask, cv::MORPH_CLOSE, kernel);

    std::vector<std::vector<cv::Point>> contours;
    std::vector<cv::Vec4i> hierarchy;
    findContours(yellowMask, contours, hierarchy, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

    crossRect.clear();

    for (size_t i = 0; i < contours.size(); i++) {
        double area = contourArea(contours[i]);
        if (area < 10 || area > 200) { // 过滤掉过大或过小的轮廓
            continue;
        }
        
        cv::Rect rect = boundingRect(contours[i]);
        
        if (rect.area() > 250 || rect.area() < 15)
        {
            continue;
        }
    
        // std::cout << "Bounding rect: x=" << rect.x << ", y=" << rect.y
        // << ", width=" << rect.width << ", height=" << rect.height << std::endl;

        float ratio = (float)rect.width / rect.height;
        // std::cout << "Aspect ratio: " << ratio << std::endl;
        if (rect.y < 0 || rect.y >= static_cast<int>(lLine.size()) || rect.y >= static_cast<int>(rLine.size())) {
            continue;
        }
        if (lLine[rect.y] < 0 || rLine[rect.y] <= lLine[rect.y]) {
            continue;
        }
        if (rect.x < lLine[rect.y] - 10 || rect.x + rect.width > rLine[rect.y] + 10) {
            continue; 
        }

        if (ratio > 0.5 && ratio < 2.5) 
        { // 近似正方形
            // std::cout << "Contour area: " << area << std::endl;
            // std::cout << "rect.area(): " << rect.area() << std::endl;
            crossRect.push_back(rect);
        }
    }
    // std::cout << "*******************************************************" << std::endl;
    if (crossRect.size() >= 3) {
        return true;
    }
    return false;
}

void Element::crossDeal1(std::vector<int> &mLine, int foresee)
{
    if (mLine.empty()) {
        return;
    }

    std::vector<cv::Point2i> centers;
    centers.reserve(crossRect.size());

    for (const auto& rect : crossRect) {
        cv::Point2i c(rect.x + rect.width / 2,
                      rect.y + rect.height / 2);
        centers.push_back(c);
    }

    if (centers.size() < 3) {
        return;
    }

    double y_mean = 0.0;
    for (const auto& c : centers) {
        y_mean += c.y;
    }
    y_mean /= centers.size();

    double weighted_sum = 0.0;
    double weight_total = 0.0;

    for (const auto& c : centers) {
        // 离平均 y 更远的黄块通常更能代表十字区域的横向展开，权重大一点。
        const double dy = std::abs(static_cast<double>(c.y) - y_mean);
        const double w = dy + 1e-3;

        weighted_sum += w * c.x;
        weight_total += w;
    }

    if (weight_total <= 1e-6) {
        return;
    }

    int center_x = static_cast<int>(weighted_sum / weight_total);
    const int n = static_cast<int>(mLine.size());
    foresee = std::clamp(foresee, 0, n - 1);

    // 十字优化：对十字中心做限幅 + 低通，避免黄块抖动导致 mLine[foresee] 一帧一跳。
    static int lastCenterX = -1;
    if (lastCenterX >= 0) {
        const int maxStep = 12;
        if (center_x > lastCenterX + maxStep) {
            center_x = lastCenterX + maxStep;
        } else if (center_x < lastCenterX - maxStep) {
            center_x = lastCenterX - maxStep;
        }
        center_x = static_cast<int>(0.65 * lastCenterX + 0.35 * center_x);
    }
    lastCenterX = center_x;

    // 不只改一个点，而是平滑 foresee 附近一段中线。
    // crossSmoothRadius 越大，十字区域越稳；crossCenterBlend 越大，越强行靠向十字中心。
    const int smoothRadius = readIntConfigQuietLocal(cross_smooth_radius_file, 12, 3, 30);
    const double centerBlend = readDoubleConfigQuietLocal(cross_center_blend_file, 0.25, 0.05, 0.80);

    const int begin = std::max(0, foresee - smoothRadius);
    const int end = std::min(n - 1, foresee + smoothRadius);

    for (int i = begin; i <= end; ++i) {
        const double distance = std::abs(i - foresee);
        const double weight = centerBlend * (1.0 - distance / (smoothRadius + 1.0));
        if (mLine[i] < 0) {
            mLine[i] = center_x;
            continue;
        }
        mLine[i] = static_cast<int>((1.0 - weight) * mLine[i] +
                                    weight * center_x);
    }
}

bool Element::findFinishLine(cv::Mat &frame,
                             std::vector<int> &lLine,
                             std::vector<int> &rLine,
                             double min_area)
{
    if (frame.empty() || lLine.empty() || rLine.empty()) {
        return false;
    }

    cv::Mat hsvImg;
    cv::cvtColor(frame, hsvImg, cv::COLOR_BGR2HSV);

    // 起终点线通常是白色横条。这里故意把阈值和形状限制写得直白一些，
    // 方便你调试时只盯这几个参数改。
    cv::Mat whiteMask;
    cv::inRange(hsvImg,
                readScalarFromFiles(finish_h_min_file, finish_s_min_file, finish_v_min_file),
                readScalarFromFiles(finish_h_max_file, finish_s_max_file, finish_v_max_file),
                whiteMask);

    cv::Mat kernel = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(3, 3));
    cv::morphologyEx(whiteMask, whiteMask, cv::MORPH_CLOSE, kernel);

    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(whiteMask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

    for (const auto &cnt : contours) {
        const double area = cv::contourArea(cnt);
        if (area < min_area) {
            continue;
        }

        const cv::Rect rect = cv::boundingRect(cnt);
        if (rect.height <= 0) {
            continue;
        }

        const double ratio = static_cast<double>(rect.width) / rect.height;
        if (ratio < 2.0) {
            continue;
        }

        const int row = std::clamp(rect.y + rect.height / 2, 0, static_cast<int>(lLine.size()) - 1);
        if (lLine[row] < 0 || rLine[row] < 0 || lLine[row] >= rLine[row]) {
            continue;
        }

        // 横线本体需要大体落在赛道内部，避免把屏幕高亮或边缘白块误识别成终点。
        if (rect.x >= lLine[row] - 10 && rect.x + rect.width <= rLine[row] + 10) {
            return true;
        }
    }
    return false;
}

cv::Mat Element::makeDebugView(cv::Mat &frame,
                               int mode,
                               const std::vector<int> *lLine,
                               const std::vector<int> *rLine)
{
    cv::Mat hsvImg;
    cv::cvtColor(frame, hsvImg, cv::COLOR_BGR2HSV);

    cv::Mat mask;
    std::string label = "mode=unknown";
    bool detected = false;

    switch (mode) {
    case 1:
        label = "sidewalk";
        cv::inRange(hsvImg,
                    readScalarFromFiles(sidewalk_h_min_file, sidewalk_s_min_file, sidewalk_v_min_file),
                    readScalarFromFiles(sidewalk_h_max_file, sidewalk_s_max_file, sidewalk_v_max_file),
                    mask);
        if (!mask.empty()) {
            mask(cv::Rect(0, 0, mask.cols, mask.rows / 2)).setTo(0);
        }
        detected = findSidewalk(frame);
        break;
    case 2:
        label = "red";
        cv::inRange(hsvImg,
                    readScalarFromFiles(red_h_min_file, red_s_min_file, red_v_min_file),
                    readScalarFromFiles(red_h_max_file, red_s_max_file, red_v_max_file),
                    mask);
        detected = (detectTrafficLightState(frame) == TrafficLightState::Red);
        break;
    case 3:
        label = "green";
        cv::inRange(hsvImg,
                    readScalarFromFiles(green_h_min_file, green_s_min_file, green_v_min_file),
                    readScalarFromFiles(green_h_max_file, green_s_max_file, green_v_max_file),
                    mask);
        detected = (detectTrafficLightState(frame) == TrafficLightState::Green);
        break;
    case 4:
        label = "finish";
        cv::inRange(hsvImg,
                    readScalarFromFiles(finish_h_min_file, finish_s_min_file, finish_v_min_file),
                    readScalarFromFiles(finish_h_max_file, finish_s_max_file, finish_v_max_file),
                    mask);
        if (lLine != nullptr && rLine != nullptr) {
            std::vector<int> left = *lLine;
            std::vector<int> right = *rLine;
            detected = findFinishLine(frame, left, right);
        }
        break;
    default:
        mask = cv::Mat::zeros(frame.size(), CV_8UC1);
        break;
    }

    cv::Mat debugView;
    cv::cvtColor(mask, debugView, cv::COLOR_GRAY2BGR);

    std::string line1 = "element=" + label;
    std::string line2 = "detected=" + std::string(detected ? "1" : "0");
    std::string line3 = "mode: 1-sidewalk 2-red 3-green 4-finish";

    cv::putText(debugView, line1, cv::Point(8, 22), cv::FONT_HERSHEY_SIMPLEX, 0.55, cv::Scalar(0, 255, 255), 2);
    cv::putText(debugView, line2, cv::Point(8, 44), cv::FONT_HERSHEY_SIMPLEX, 0.55, cv::Scalar(0, 255, 255), 2);
    cv::putText(debugView, line3, cv::Point(8, 66), cv::FONT_HERSHEY_SIMPLEX, 0.45, cv::Scalar(255, 255, 0), 1);

    return debugView;
}
