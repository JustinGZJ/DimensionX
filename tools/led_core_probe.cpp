#include "../DimensionX/ledcoreinspection.h"
#include "../third_party/VinoRT/ObjectDetectionInfer.h"

#include <filesystem>
#include <fstream>
#include <iostream>

namespace fs = std::filesystem;

static std::vector<cv::Vec3f> findLensCircles(const cv::Mat &image)
{
    cv::Mat value;
    std::vector<cv::Mat> channels;
    cv::split(image, channels);
    cv::max(channels[0], channels[1], value);
    cv::max(value, channels[2], value);
    cv::medianBlur(value, value, 7);

    std::vector<cv::Vec3f> circles;
    const int minSide = (std::min)(image.cols, image.rows);
    cv::HoughCircles(value, circles, cv::HOUGH_GRADIENT, 1.2, 120.0,
                     70.0, 30.0, (std::max)(50, minSide / 18), minSide / 7);
    return circles;
}

int main(int argc, char **argv)
{
    if(argc < 3){
        std::cerr << "usage: led_core_probe <image-or-directory> <output-directory>\n";
        return 2;
    }

    const fs::path inputPath = fs::u8path(argv[1]);
    const fs::path outputDirectory = fs::u8path(argv[2]);
    fs::create_directories(outputDirectory);

    ObjectDetectionInfer detector;
    const std::string loadResult = detector.LoadModel("DL/best.onnx", "DL/classes.txt", false);
    const bool detectorReady = loadResult == "OK";
    if(detectorReady){
        detector.setThreshold(0.20, 0.20, 0.50);
        std::cout << "detector=YOLO model=DL/best.onnx\n";
    }
    else{
        std::cerr << "YOLO load failed: " << loadResult << "; falling back to Hough circles\n";
    }

    std::vector<fs::path> files;
    if(fs::is_directory(inputPath)){
        for(const auto &entry : fs::directory_iterator(inputPath)){
            const std::string extension = entry.path().extension().string();
            if(entry.is_regular_file() &&
               (extension == ".jpg" || extension == ".jpeg" || extension == ".png" || extension == ".bmp")){
                files.push_back(entry.path());
            }
        }
        std::sort(files.begin(), files.end());
    }
    else{
        files.push_back(inputPath);
    }

    int totalRings = 0;
    int totalCores = 0;
    int totalNoLed = 0;
    std::ofstream summary(outputDirectory / "summary.csv", std::ios::trunc);
    summary << "file,detections,valid_objects,edge_or_bad_box_skipped,inner_rings,cores,no_led,"
               "unresolved,bias_ng,leak_ng,max_offset_px,max_leak_px2\n";
    std::ofstream objects(outputDirectory / "objects.csv", std::ios::trunc);
    objects << "file,object,box_center_x,box_center_y,ring_center_x,ring_center_y,"
               "ring_to_box_center_px,ring_radius_px,core_center_x,core_center_y,"
               "bias_px,leak_px2,status\n";
    for(const fs::path &file : files){
        cv::Mat image = cv::imread(file.string(), cv::IMREAD_COLOR);
        if(image.empty()){
            std::cerr << "load failed: " << file.string() << '\n';
            continue;
        }

        cv::Mat marked = image.clone();
        std::vector<Detection> detections;
        if(detectorReady){
            detections = detector.Infer(image);
        }
        const auto circles = detectorReady ? std::vector<cv::Vec3f>() : findLensCircles(image);
        int imageRings = 0;
        int imageCores = 0;
        int skippedBoxes = 0;
        int biasNgCount = 0;
        int leakNgCount = 0;
        double maxOffset = 0.0;
        double maxLeak = 0.0;
        std::vector<cv::Rect> objectRects;
        if(detectorReady){
            for(const Detection &detection : detections){
                cv::rectangle(marked, detection.box, cv::Scalar(255, 128, 0), 2);
                char label[128];
                sprintf_s(label, "%s %.2f", detection.className.c_str(), detection.confidence);
                cv::putText(marked, label,
                            cv::Point(detection.box.x, (std::max)(16, detection.box.y - 4)),
                            cv::FONT_HERSHEY_SIMPLEX, 0.45, cv::Scalar(255, 128, 0), 1, cv::LINE_AA);

                const double aspect = detection.box.height > 0
                                          ? static_cast<double>(detection.box.width) / detection.box.height
                                          : 0.0;
                const int edgeMargin = (std::max)(6,
                    cvRound((std::min)(detection.box.width, detection.box.height) * 0.05));
                const bool touchesEdge = detection.box.x <= edgeMargin
                                         || detection.box.y <= edgeMargin
                                         || detection.box.br().x >= image.cols - edgeMargin
                                         || detection.box.br().y >= image.rows - edgeMargin;
                const bool badBox = detection.box.width < 100 || detection.box.height < 100
                                    || aspect < 0.68 || aspect > 1.47;
                if(touchesEdge || badBox){
                    ++skippedBoxes;
                    cv::putText(marked, "SKIP:partial/bad-box",
                                cv::Point(detection.box.x, (std::max)(32, detection.box.y + 16)),
                                cv::FONT_HERSHEY_SIMPLEX, 0.42, cv::Scalar(128, 128, 128), 1, cv::LINE_AA);
                    continue;
                }
                objectRects.push_back(detection.box);
            }
        }
        else{
            for(const cv::Vec3f &circle : circles){
                const int radius = cvRound(circle[2] * 1.08);
                objectRects.emplace_back(cvRound(circle[0]) - radius, cvRound(circle[1]) - radius,
                                         radius * 2, radius * 2);
            }
        }

        int objectIndex = 0;
        for(const cv::Rect &rect : objectRects){
            ++objectIndex;
            LedCoreInspection::Result result;
            LedCoreInspection::Parameters parameters;
            parameters.brightnessFloor = 220.0;
            parameters.referenceCenter = cv::Point2d(rect.x + rect.width * 0.5,
                                                      rect.y + rect.height * 0.5);
            if(!LedCoreInspection::Inspect(image, rect, result, parameters)){
                objects << file.filename().string() << ',' << objectIndex << ','
                        << parameters.referenceCenter.x << ',' << parameters.referenceCenter.y
                        << ",,,,,,,,UNRESOLVED\n";
                continue;
            }
            ++imageRings;
            imageCores += result.coreFound ? 1 : 0;
            if(result.coreFound){
                maxOffset = (std::max)(maxOffset, result.biasDistance);
                maxLeak = (std::max)(maxLeak, result.leakArea);
                biasNgCount += result.biasDistance > 12.0 ? 1 : 0;
                leakNgCount += result.leakArea >= 300.0 ? 1 : 0;
            }
            LedCoreInspection::Draw(marked, result, 12.0, 300.0, true);
            const double ringToBoxCenter = cv::norm(result.ringCenter - parameters.referenceCenter);
            objects << file.filename().string() << ',' << objectIndex << ','
                    << parameters.referenceCenter.x << ',' << parameters.referenceCenter.y << ','
                    << result.ringCenter.x << ',' << result.ringCenter.y << ','
                    << ringToBoxCenter << ',' << result.ringRadius << ','
                    << result.coreCenter.x << ',' << result.coreCenter.y << ','
                    << result.biasDistance << ',' << result.leakArea << ','
                    << (result.coreFound ? "OK" : "NO_LED") << '\n';
        }

        const int imageNoLed = imageRings - imageCores;
        const int unresolved = static_cast<int>(objectRects.size()) - imageRings;
        totalRings += imageRings;
        totalCores += imageCores;
        totalNoLed += imageNoLed;
        const fs::path outputPath = outputDirectory / file.filename();
        cv::imwrite(outputPath.string(), marked);
        const int detectionCount = detectorReady ? static_cast<int>(detections.size())
                                                 : static_cast<int>(circles.size());
        std::cout << file.filename().string() << " detections=" << detectionCount
                  << " valid=" << objectRects.size() << " skipped=" << skippedBoxes
                  << " ring=" << imageRings << " core=" << imageCores
                  << " no_led=" << imageNoLed << " unresolved=" << unresolved
                  << " bias_ng=" << biasNgCount << " leak_ng=" << leakNgCount << '\n';
        summary << file.filename().string() << ',' << detectionCount << ',' << objectRects.size()
                << ',' << skippedBoxes << ',' << imageRings << ',' << imageCores << ','
                << imageNoLed << ',' << unresolved << ',' << biasNgCount << ',' << leakNgCount
                << ',' << maxOffset << ',' << maxLeak << '\n';
    }

    std::cout << "summary files=" << files.size() << " ring=" << totalRings
              << " core=" << totalCores << " no_led=" << totalNoLed << '\n';
    return totalRings > 0 && totalCores > 0 ? 0 : 1;
}
