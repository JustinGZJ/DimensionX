#ifndef LEDCOREINSPECTION_H
#define LEDCOREINSPECTION_H

#include <opencv.hpp>

namespace LedCoreInspection {

struct Parameters
{
    double expectedRingRadiusRatio = 0.15;
    double minRingRadiusRatio = 0.13;
    double maxRingRadiusRatio = 0.17;
    double maxRingCenterOffsetRatio = 0.06;
    double brightnessFloor = 200.0;
    double leakBoundaryMargin = 1.0;
    // Global image coordinate. A negative value uses the object ROI center.
    cv::Point2d referenceCenter = cv::Point2d(-1.0, -1.0);
};

struct Result
{
    bool ringFound = false;
    bool coreFound = false;
    cv::Rect roi;
    cv::Point2d ringCenter = cv::Point2d(-1.0, -1.0);
    cv::Point2d coreCenter = cv::Point2d(-1.0, -1.0);
    double ringRadius = 0.0;
    double coreRadius = 0.0;
    double coreArea = 0.0;
    double biasDistance = 0.0;
    double leakArea = 0.0;
    double coreThreshold = 0.0;
    double leakThreshold = 0.0;
    std::vector<std::vector<cv::Point>> leakContours;
};

bool Inspect(const cv::Mat &image,
             const cv::Rect &objectRect,
             Result &result,
             const Parameters &parameters = Parameters());

void Draw(cv::Mat &image,
          const Result &result,
          double biasLimit,
          double leakAreaLimit,
          bool drawText = true);

}

#endif // LEDCOREINSPECTION_H
