#pragma once

#include <iostream>
#include <chrono> 
#include <string>
#include <vector>
#include <opencv2/core.hpp>

#include "imgCorrect.hpp"

class ImgProcess: public ImgCorrect {
public:
    ImgProcess(std::string ConfigPath, cv::Size imgSize);
    ImgProcess();
    ~ImgProcess();
    void imgGetRoiAndResize(cv::Mat &inputImg, cv::Mat &outputImg, cv::Size resizeSize = cv::Size(150, 100), cv::Rect roi = cv::Rect(0, 0, 312, 160), cv::Rect imgCorrectRoi = cv::Rect(0, 10, 320, 220));
    void fpsUpdate();
    int imgBinarize(cv::Mat &inputImg, cv::Mat &binarizeImg);
    void getBorder(cv::Mat &binarizeImg, std::vector<int> &lLine, std::vector<int> &rLine, std::vector<int> &mLine);
    void getBorder1(cv::Mat &binarizeImg, std::vector<int> &lLine, std::vector<int> &rLine, std::vector<int> &mLine);
    void drawLine(cv::Mat &img, std::vector<int> &line, const cv::Scalar &color);
    // 调试时建议固定显示 2~4 行状态文本，不要一次塞太多内容。
    // 现场真正有用的通常只有：lap / segment / action / stop。
    void showImg(cv::Mat &binarizedFrame,
                 std::vector<int> &lLine,
                 std::vector<int> &rLine,
                 std::vector<int> &mLine,
                 const cv::Point &previewPoint = cv::Point(-1, -1),
                 const std::vector<std::string> &overlayLines = {});

private:
    bool enableImgCorrect = false;
    std::chrono::steady_clock::time_point last_time_;
    int frame_count_;
};
