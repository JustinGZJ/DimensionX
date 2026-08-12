#include "ledcoreinspection.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace LedCoreInspection {
namespace {

cv::Mat ToValueImage(const cv::Mat &image)
{
    cv::Mat source;
    if(image.depth() == CV_8U){
        source = image;
    }
    else{
        double minValue = 0.0;
        double maxValue = 0.0;
        cv::minMaxLoc(image.reshape(1), &minValue, &maxValue);
        const double scale = maxValue > minValue ? 255.0 / (maxValue - minValue) : 1.0;
        image.convertTo(source, CV_8U, scale, -minValue * scale);
    }

    cv::Mat value;
    if(source.channels() == 1){
        value = source.clone();
    }
    else{
        cv::Mat bgr;
        if(source.channels() == 4){
            cv::cvtColor(source, bgr, cv::COLOR_BGRA2BGR);
        }
        else{
            bgr = source;
        }
        std::vector<cv::Mat> channels;
        cv::split(bgr, channels);
        (cv::max)(channels[0], channels[1], value);
        (cv::max)(value, channels[2], value);
    }
    return value;
}

double CircleEdgeCoverage(const cv::Mat &edges,
                          const cv::Point2f &center,
                          double radius)
{
    constexpr int sampleCount = 144;
    constexpr int radialTolerance = 2;
    int hits = 0;
    for(int i = 0; i < sampleCount; ++i){
        const double angle = 2.0 * CV_PI * i / sampleCount;
        const double cosine = std::cos(angle);
        const double sine = std::sin(angle);
        bool hit = false;
        for(int delta = -radialTolerance; delta <= radialTolerance && !hit; ++delta){
            const int x = cvRound(center.x + (radius + delta) * cosine);
            const int y = cvRound(center.y + (radius + delta) * sine);
            if(x >= 0 && x < edges.cols && y >= 0 && y < edges.rows && edges.at<uchar>(y, x) != 0){
                hit = true;
            }
        }
        if(hit){
            ++hits;
        }
    }
    return static_cast<double>(hits) / sampleCount;
}

double CircleGradientScore(const cv::Mat &gradient,
                           const cv::Point2f &center,
                           double radius)
{
    constexpr int sampleCount = 144;
    double sum = 0.0;
    int valid = 0;
    for(int i = 0; i < sampleCount; ++i){
        const double angle = 2.0 * CV_PI * i / sampleCount;
        const int x = cvRound(center.x + radius * std::cos(angle));
        const int y = cvRound(center.y + radius * std::sin(angle));
        if(x >= 0 && x < gradient.cols && y >= 0 && y < gradient.rows){
            sum += gradient.at<float>(y, x);
            ++valid;
        }
    }
    return valid > 0 ? sum / valid : 0.0;
}

bool FindInnerRing(const cv::Mat &gray,
                   const Parameters &parameters,
                   const cv::Point2f &referenceCenter,
                   cv::Point2f &bestCenter,
                   double &bestRadius)
{
    const int minSide = (std::min)(gray.cols, gray.rows);
    if(minSide < 40){
        return false;
    }

    cv::Mat smoothed;
    cv::GaussianBlur(gray, smoothed, cv::Size(5, 5), 1.2);

    cv::Scalar meanValue;
    cv::Scalar deviation;
    cv::meanStdDev(smoothed, meanValue, deviation);
    const double lowThreshold = (std::max)(12.0, meanValue[0] * 0.45);
    const double highThreshold = (std::max)(35.0, lowThreshold * 2.5);

    cv::Mat edges;
    cv::Canny(smoothed, edges, lowThreshold, highThreshold);

    cv::Mat gradientX;
    cv::Mat gradientY;
    cv::Mat gradient;
    cv::Sobel(smoothed, gradientX, CV_32F, 1, 0, 3);
    cv::Sobel(smoothed, gradientY, CV_32F, 0, 1, 3);
    cv::magnitude(gradientX, gradientY, gradient);
    const double meanGradient = (std::max)(1.0, cv::mean(gradient)[0]);

    const int minRadius = (std::max)(6, cvRound(minSide * parameters.minRingRadiusRatio));
    const int maxRadius = (std::max)(minRadius + 2, cvRound(minSide * parameters.maxRingRadiusRatio));
    const cv::Point2f roiCenter = referenceCenter;

    std::vector<cv::Vec3f> candidates;
    cv::HoughCircles(smoothed, candidates, cv::HOUGH_GRADIENT, 1.0,
                     (std::max)(8.0, minSide * 0.06), highThreshold,
                     (std::max)(10.0, minSide * 0.075), minRadius, maxRadius);

    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(edges.clone(), contours, cv::RETR_LIST, cv::CHAIN_APPROX_NONE);
    for(const auto &contour : contours){
        if(contour.size() < 20){
            continue;
        }
        const cv::RotatedRect ellipse = cv::fitEllipse(contour);
        const double majorAxis = (std::max)(ellipse.size.width, ellipse.size.height);
        const double minorAxis = (std::min)(ellipse.size.width, ellipse.size.height);
        if(majorAxis <= 0.0 || minorAxis / majorAxis < 0.68){
            continue;
        }
        const double radius = (majorAxis + minorAxis) * 0.25;
        if(radius >= minRadius && radius <= maxRadius){
            candidates.emplace_back(ellipse.center.x, ellipse.center.y, static_cast<float>(radius));
        }
    }

    auto evaluateCandidates = [&](const std::vector<cv::Vec3f> &items){
        double bestScore = -(std::numeric_limits<double>::max)();
        double bestCoverage = 0.0;
        cv::Point2f selectedCenter;
        double selectedRadius = 0.0;
        for(const cv::Vec3f &candidate : items){
            const cv::Point2f candidateCenter(candidate[0], candidate[1]);
            const double radius = candidate[2];
            const double centerDistance = cv::norm(candidateCenter - roiCenter);
            const double centerRatio = centerDistance / minSide;
            if(centerRatio > parameters.maxRingCenterOffsetRatio){
                continue;
            }

            const double radiusRatio = radius / minSide;
            // The inspection datum is the lens center. Candidate circles only suggest a radius;
            // local crescents and bloom must not move the datum away from the lens center.
            const double coverage = CircleEdgeCoverage(edges, roiCenter, radius);
            const double gradientScore = CircleGradientScore(gradient, roiCenter, radius) / meanGradient;
            const double radiusError = std::abs(radiusRatio - parameters.expectedRingRadiusRatio);
            const double score = coverage * 7.0 + (std::min)(gradientScore, 6.0) * 0.28
                                 - centerRatio * 14.0 - radiusError * 14.0
                                 + radiusRatio * 0.25;
            if(score > bestScore){
                bestScore = score;
                bestCoverage = coverage;
                selectedCenter = roiCenter;
                selectedRadius = radius;
            }
        }
        if(bestScore > 0.0 && bestCoverage >= 0.16){
            bestCenter = selectedCenter;
            bestRadius = selectedRadius;
            return true;
        }
        return false;
    };

    if(evaluateCandidates(candidates)){
        return true;
    }

    // A deterministic radial-search fallback stabilizes weak or partially occluded rings.
    candidates.clear();
    const int radiusStep = (std::max)(1, cvRound(minSide * 0.012));
    for(int radius = minRadius; radius <= maxRadius; radius += radiusStep){
        candidates.emplace_back(roiCenter.x, roiCenter.y, static_cast<float>(radius));
    }
    if(evaluateCandidates(candidates)){
        return true;
    }

    // The products share the same optical geometry. A weak edge must not turn into either
    // an unresolved lamp or a circle fitted to a nearby glare crescent.
    bestCenter = roiCenter;
    bestRadius = minSide * parameters.expectedRingRadiusRatio;
    return true;
}

bool SelectCore(const cv::Mat &gray,
                const cv::Point2f &ringCenter,
                double ringRadius,
                double brightnessFloor,
                cv::Mat &selectedCore,
                cv::Point2d &center,
                double &radius,
                double &area,
                double &usedThreshold)
{
    cv::Mat innerMask = cv::Mat::zeros(gray.size(), CV_8UC1);
    cv::circle(innerMask, ringCenter, cvRound(ringRadius * 1.02), cv::Scalar(255), -1);

    double minGray = 0.0;
    double maxGray = 0.0;
    cv::minMaxLoc(gray, &minGray, &maxGray, nullptr, nullptr, innerMask);
    if(maxGray - minGray < 8.0){
        return false;
    }

    const double drops[] = {10.0, 20.0, 35.0};
    for(double drop : drops){
        usedThreshold = (std::max)(brightnessFloor, maxGray - drop);
        cv::Mat mask;
        cv::threshold(gray, mask, usedThreshold, 255, cv::THRESH_BINARY);
        cv::bitwise_and(mask, innerMask, mask);
        cv::morphologyEx(mask, mask, cv::MORPH_OPEN,
                         cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(3, 3)));

        cv::Mat labels;
        cv::Mat stats;
        cv::Mat centroids;
        const int count = cv::connectedComponentsWithStats(mask, labels, stats, centroids, 8);
        int bestLabel = -1;
        double bestScore = -1.0;
        for(int label = 1; label < count; ++label){
            const int componentArea = stats.at<int>(label, cv::CC_STAT_AREA);
            if(componentArea < 5 || componentArea > CV_PI * ringRadius * ringRadius * 1.10){
                continue;
            }
            const cv::Point2d componentCenter(centroids.at<double>(label, 0),
                                              centroids.at<double>(label, 1));
            const double distance = cv::norm(componentCenter - cv::Point2d(ringCenter));
            if(distance > ringRadius * 1.02){
                continue;
            }
            cv::Mat componentMask = labels == label;
            const double componentMean = cv::mean(gray, componentMask)[0];
            const double score = componentArea * (0.5 + componentMean / 255.0)
                                 / (1.0 + 0.25 * distance / (std::max)(1.0, ringRadius));
            if(score > bestScore){
                bestScore = score;
                bestLabel = label;
            }
        }

        if(bestLabel < 0){
            continue;
        }

        selectedCore = labels == bestLabel;
        center = cv::Point2d(centroids.at<double>(bestLabel, 0),
                             centroids.at<double>(bestLabel, 1));
        area = stats.at<int>(bestLabel, cv::CC_STAT_AREA);
        std::vector<std::vector<cv::Point>> contours;
        cv::findContours(selectedCore.clone(), contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
        cv::Point2f enclosingCenter;
        float enclosingRadius = 0.0f;
        if(!contours.empty()){
            const auto largest = std::max_element(contours.begin(), contours.end(),
                                                   [](const auto &left, const auto &right){
                                                       return cv::contourArea(left) < cv::contourArea(right);
                                                   });
            cv::minEnclosingCircle(*largest, enclosingCenter, enclosingRadius);
        }
        radius = (std::max)(static_cast<double>(enclosingRadius), std::sqrt(area / CV_PI));
        return true;
    }
    return false;
}

void FindLeak(const cv::Mat &gray,
              const cv::Mat &selectedCore,
              const cv::Point2d &ringCenter,
              double ringRadius,
              double brightnessFloor,
              double boundaryMargin,
              double &usedThreshold,
              double &leakArea,
              std::vector<std::vector<cv::Point>> &leakContours)
{
    double minGray = 0.0;
    double maxGray = 0.0;
    cv::minMaxLoc(gray, &minGray, &maxGray);
    usedThreshold = (std::max)(brightnessFloor, maxGray - 45.0);

    cv::Mat brightMask;
    cv::threshold(gray, brightMask, usedThreshold, 255, cv::THRESH_BINARY);
    cv::Mat searchMask = cv::Mat::zeros(gray.size(), CV_8UC1);
    cv::circle(searchMask, ringCenter, cvRound(ringRadius * 1.40), cv::Scalar(255), -1);
    cv::bitwise_and(brightMask, searchMask, brightMask);
    cv::morphologyEx(brightMask, brightMask, cv::MORPH_CLOSE,
                     cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(3, 3)));

    cv::Mat labels;
    cv::Mat stats;
    cv::Mat centroids;
    const int count = cv::connectedComponentsWithStats(brightMask, labels, stats, centroids, 8);
    int sourceLabel = -1;
    int bestOverlap = 0;
    for(int label = 1; label < count; ++label){
        cv::Mat overlap;
        cv::bitwise_and(labels == label, selectedCore, overlap);
        const int overlapArea = cv::countNonZero(overlap);
        if(overlapArea > bestOverlap){
            bestOverlap = overlapArea;
            sourceLabel = label;
        }
    }
    if(sourceLabel < 0){
        return;
    }

    cv::Mat allowedMask = cv::Mat::zeros(gray.size(), CV_8UC1);
    const double allowedRadius = (std::max)(1.0, ringRadius - boundaryMargin);
    cv::circle(allowedMask, ringCenter, cvRound(allowedRadius), cv::Scalar(255), -1);
    cv::Mat outsideMask;
    cv::bitwise_not(allowedMask, outsideMask);
    cv::Mat leakMask;
    cv::bitwise_and(labels == sourceLabel, outsideMask, leakMask);
    cv::morphologyEx(leakMask, leakMask, cv::MORPH_OPEN,
                     cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(3, 3)));

    leakArea = cv::countNonZero(leakMask);
    cv::findContours(leakMask, leakContours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
}

void DrawCross(cv::Mat &image, const cv::Point2d &point, const cv::Scalar &color, int size)
{
    const cv::Point center(cvRound(point.x), cvRound(point.y));
    cv::line(image, cv::Point(center.x - size, center.y), cv::Point(center.x + size, center.y),
             cv::Scalar(0, 0, 0), 5, cv::LINE_AA);
    cv::line(image, cv::Point(center.x, center.y - size), cv::Point(center.x, center.y + size),
             cv::Scalar(0, 0, 0), 5, cv::LINE_AA);
    cv::line(image, cv::Point(center.x - size, center.y), cv::Point(center.x + size, center.y),
             color, 2, cv::LINE_AA);
    cv::line(image, cv::Point(center.x, center.y - size), cv::Point(center.x, center.y + size),
             color, 2, cv::LINE_AA);
}

void DrawText(cv::Mat &image, const std::string &text, const cv::Point &origin,
              const cv::Scalar &color)
{
    cv::putText(image, text, origin, cv::FONT_HERSHEY_SIMPLEX, 0.48,
                cv::Scalar(0, 0, 0), 4, cv::LINE_AA);
    cv::putText(image, text, origin, cv::FONT_HERSHEY_SIMPLEX, 0.48,
                color, 1, cv::LINE_AA);
}

}

bool Inspect(const cv::Mat &image,
             const cv::Rect &objectRect,
             Result &result,
             const Parameters &parameters)
{
    result = Result();
    if(image.empty()){
        return false;
    }

    const cv::Rect imageRect(0, 0, image.cols, image.rows);
    result.roi = objectRect & imageRect;
    if(result.roi.width < 40 || result.roi.height < 40){
        return false;
    }

    cv::Mat gray = ToValueImage(image(result.roi));
    cv::medianBlur(gray, gray, 5);

    cv::Point2f referenceCenter(gray.cols * 0.5f, gray.rows * 0.5f);
    if(parameters.referenceCenter.x >= result.roi.x
       && parameters.referenceCenter.x < result.roi.br().x
       && parameters.referenceCenter.y >= result.roi.y
       && parameters.referenceCenter.y < result.roi.br().y){
        referenceCenter.x = static_cast<float>(parameters.referenceCenter.x - result.roi.x);
        referenceCenter.y = static_cast<float>(parameters.referenceCenter.y - result.roi.y);
    }

    cv::Point2f localRingCenter;
    double ringRadius = 0.0;
    if(!FindInnerRing(gray, parameters, referenceCenter, localRingCenter, ringRadius)){
        return false;
    }

    result.ringFound = true;
    result.ringCenter = cv::Point2d(localRingCenter.x + result.roi.x,
                                    localRingCenter.y + result.roi.y);
    result.ringRadius = ringRadius;

    cv::Mat selectedCore;
    cv::Point2d localCoreCenter;
    if(!SelectCore(gray, localRingCenter, ringRadius, parameters.brightnessFloor,
                   selectedCore, localCoreCenter, result.coreRadius, result.coreArea,
                   result.coreThreshold)){
        return true;
    }

    result.coreFound = true;
    result.coreCenter = cv::Point2d(localCoreCenter.x + result.roi.x,
                                    localCoreCenter.y + result.roi.y);
    result.biasDistance = cv::norm(localCoreCenter - cv::Point2d(localRingCenter));

    std::vector<std::vector<cv::Point>> localLeakContours;
    FindLeak(gray, selectedCore, localRingCenter, ringRadius,
             parameters.brightnessFloor, parameters.leakBoundaryMargin,
             result.leakThreshold, result.leakArea, localLeakContours);
    result.leakContours = std::move(localLeakContours);
    for(auto &contour : result.leakContours){
        for(cv::Point &point : contour){
            point += result.roi.tl();
        }
    }
    return true;
}

void Draw(cv::Mat &image,
          const Result &result,
          double biasLimit,
          double leakAreaLimit,
          bool drawText)
{
    if(image.empty() || !result.ringFound){
        return;
    }
    const bool coreMissing = !result.coreFound;
    const bool biasNG = result.coreFound && biasLimit >= 0.0 && result.biasDistance > biasLimit;
    const bool leakNG = leakAreaLimit >= 0.0 && result.leakArea >= leakAreaLimit;
    const cv::Scalar stateColor = (coreMissing || biasNG || leakNG) ? cv::Scalar(0, 0, 255)
                                                                    : cv::Scalar(0, 220, 0);

    const cv::Point ringCenter(cvRound(result.ringCenter.x), cvRound(result.ringCenter.y));
    cv::circle(image, ringCenter, cvRound(result.ringRadius), cv::Scalar(0, 0, 0), 5, cv::LINE_AA);
    cv::circle(image, ringCenter, cvRound(result.ringRadius), cv::Scalar(255, 255, 0), 2, cv::LINE_AA);
    DrawCross(image, result.ringCenter, cv::Scalar(0, 255, 255), 8);

    if(result.coreFound){
        const cv::Point coreCenter(cvRound(result.coreCenter.x), cvRound(result.coreCenter.y));
        cv::circle(image, coreCenter, (std::max)(2, cvRound(result.coreRadius)),
                   cv::Scalar(0, 0, 0), 5, cv::LINE_AA);
        cv::circle(image, coreCenter, (std::max)(2, cvRound(result.coreRadius)),
                   cv::Scalar(255, 0, 255), 2, cv::LINE_AA);
        DrawCross(image, result.coreCenter, stateColor, 6);
        cv::arrowedLine(image, coreCenter, ringCenter, cv::Scalar(0, 0, 0), 5, cv::LINE_AA, 0, 0.25);
        cv::arrowedLine(image, coreCenter, ringCenter, stateColor, 2, cv::LINE_AA, 0, 0.25);
    }

    if(!result.leakContours.empty()){
        cv::drawContours(image, result.leakContours, -1, cv::Scalar(0, 0, 0), 5, cv::LINE_AA);
        cv::drawContours(image, result.leakContours, -1,
                         leakNG ? cv::Scalar(0, 0, 255) : cv::Scalar(0, 165, 255),
                         2, cv::LINE_AA);
    }

    if(drawText){
        const int x = (std::max)(0, result.roi.x);
        const int y = (std::max)(18, result.roi.y + 18);
        char line[128];
        if(result.coreFound){
            sprintf_s(line, "Offset:%.2fpx  Leak:%.0fpx", result.biasDistance, result.leakArea);
        }
        else{
            sprintf_s(line, "Core:NotFound");
        }
        DrawText(image, line, cv::Point(x, y), stateColor);
    }
}

}
