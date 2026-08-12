#include "pch.h"
#include "machine.h"
#include "cvalgrothim.h"
#include "formhistory.h"
#include "ledcoreinspection.h"
#include "Windows.h"
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QStringList>
#include <QTextStream>
#include <limits>
using namespace HalconCpp;

namespace {

constexpr double LIGHT_OFF_OK_BRIGHTNESS = 30.0;
constexpr double LEAK_LED_GUARD_DILATION_RATIO = 0.12;

bool IsELightOffClass(const std::string &className)
{
    return QString::fromStdString(className).compare("E-LightOff", Qt::CaseInsensitive) == 0;
}

bool IsELightOffBrightnessOK(const WrapMat::Info &info)
{
    return IsELightOffClass(info.Classes) && (info.Brightness > LIGHT_OFF_OK_BRIGHTNESS);
}

bool IsLeakInfo(const WrapMat::Info &info)
{
    const QString classes = QString::fromStdString(info.Classes);
    return info.LED_LeakArea > 0.0 ||
           classes.contains("Leak", Qt::CaseInsensitive) ||
           classes.contains(QStringLiteral("漏光"), Qt::CaseInsensitive);
}

const char *DisplayInfoColor(const WrapMat::Info &info)
{
    return IsLeakInfo(info) ? "yellow" : info.ColorStr.c_str();
}

bool FitLensEllipse(const cv::Mat &image,
                    const cv::Rect &rect,
                    double &centerX,
                    double &centerY,
                    double &radius,
                    cv::RotatedRect &ellipse)
{
    if(image.empty()){
        return false;
    }

    cv::Rect imageRect(0, 0, image.cols, image.rows);
    cv::Rect roiRect = rect & imageRect;
    if(roiRect.width < 40 || roiRect.height < 40){
        return false;
    }

    cv::Mat roi = image(roiRect);
    cv::Mat gray;
    if(roi.channels() == 3){
        cv::cvtColor(roi, gray, cv::COLOR_BGR2GRAY);
    }
    else{
        gray = roi.clone();
    }

    cv::medianBlur(gray, gray, 5);
    const int minSide = (std::min)(roiRect.width, roiRect.height);
    cv::Mat edges;
    cv::Canny(gray, edges, 40, 120);
    cv::dilate(edges, edges, cv::Mat(), cv::Point(-1, -1), 1);

    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(edges, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_NONE);
    if(contours.empty()){
        return false;
    }

    const cv::Point2f roiCenter(roiRect.width * 0.5f, roiRect.height * 0.5f);
    double bestScore = (std::numeric_limits<double>::max)();
    cv::RotatedRect bestEllipse;
    const double expectedDiameter = minSide * 0.82;

    for(const auto &contour : contours){
        if(contour.size() < 20){
            continue;
        }

        cv::RotatedRect candidate = cv::fitEllipse(contour);
        const double majorAxis = (std::max)(candidate.size.width, candidate.size.height);
        const double minorAxis = (std::min)(candidate.size.width, candidate.size.height);
        if(minorAxis < minSide * 0.62 || majorAxis < minSide * 0.70 || majorAxis > minSide * 1.08){
            continue;
        }
        if(minorAxis / majorAxis < 0.55){
            continue;
        }

        const double dx = candidate.center.x - roiCenter.x;
        const double dy = candidate.center.y - roiCenter.y;
        const double centerDistance = std::sqrt(dx*dx + dy*dy);
        const double diameterError = std::abs((majorAxis + minorAxis) * 0.5 - expectedDiameter);
        const double area = cv::contourArea(contour);
        const double score = centerDistance + diameterError * 0.35 - area * 0.0010;
        if(score < bestScore){
            bestScore = score;
            bestEllipse = candidate;
        }
    }

    if(bestScore == (std::numeric_limits<double>::max)()){
        return false;
    }

    const double bestDx = bestEllipse.center.x - roiCenter.x;
    const double bestDy = bestEllipse.center.y - roiCenter.y;
    const double bestCenterDistance = std::sqrt(bestDx*bestDx + bestDy*bestDy);
    if(bestCenterDistance > minSide * 0.16){
        return false;
    }

    ellipse = bestEllipse;
    ellipse.center.x += roiRect.x;
    ellipse.center.y += roiRect.y;
    centerX = ellipse.center.x;
    centerY = ellipse.center.y;
    radius = ((std::max)(ellipse.size.width, ellipse.size.height)) * 0.5;
    return true;
}

bool IsLeakSkippedByColumn(int mapIdx, int snapIndex)
{
    if(snapIndex <= 0){
        return false;
    }

    // SnapIndex is 1-based; map index is 0-based.
    int mapIndex = snapIndex - 1;
    QStringList columnMap = GetSettingS(KEY_LEAK_COLUMN_MAP(mapIdx)).split(",", Qt::SkipEmptyParts);
    if(mapIndex >= columnMap.size()){
        return false;
    }

    bool ok = false;
    int zeroBasedColumn = columnMap.at(mapIndex).trimmed().toInt(&ok);
    if(!ok){
        return false;
    }

    int oneBasedColumn = zeroBasedColumn + 1;
    QStringList skipColumns = GetSettingS(KEY_LEAK_SKIP_COLUMNS(mapIdx)).split(",", Qt::SkipEmptyParts);
    for(const QString &item : skipColumns){
        bool ok2 = false;
        int column = item.trimmed().toInt(&ok2);
        if(!ok2){
            continue;
        }

        if(column == zeroBasedColumn || column == oneBasedColumn){
            return true;
        }
    }
    return false;
}

QString ResultName(int result)
{
    QStringList names;
    if(HAS_MASK(result, WrapMat::RESULT::NG)){
        names << "NG";
    }
    if(HAS_MASK(result, WrapMat::RESULT::RECHECK)){
        names << "RECHECK";
    }
    if(HAS_MASK(result, WrapMat::RESULT::OK)){
        names << "OK";
    }
    if(names.isEmpty()){
        names << "UNCHECK";
    }
    return names.join("|");
}

QString ClassListText(const std::vector<std::string> &classes)
{
    QStringList items;
    for(const auto &name : classes){
        items << QString::fromStdString(name);
    }
    return items.join(";");
}

QString RectText(const cv::Rect &rect)
{
    return QString("x=%1,y=%2,w=%3,h=%4")
        .arg(rect.x)
        .arg(rect.y)
        .arg(rect.width)
        .arg(rect.height);
}

int GetInfoResult(const WrapMat::Info &info)
{
    if(IsELightOffBrightnessOK(info)){
        return (int)WrapMat::RESULT::OK;
    }
    if(WrapMat::contains(WrapMat::getClassesRecheck(), info.Classes)){
        return (int)WrapMat::RESULT::RECHECK;
    }
    if(!WrapMat::contains(WrapMat::getClassesOK(), info.Classes)){
        return (int)WrapMat::RESULT::NG;
    }
    return (int)WrapMat::RESULT::OK;
}

void ApplyLightOffBrightnessOverride(WrapMat &wrapMat)
{
    if(wrapMat.Infos.empty()){
        return;
    }

    int result = (int)WrapMat::RESULT::UNCHECK;
    for(auto &info : wrapMat.Infos){
        int infoResult = GetInfoResult(info);
        result |= infoResult;

        if(infoResult == (int)WrapMat::RESULT::NG){
            info.Color = cv::Scalar(255,0,0);
            info.ColorStr = "red";
        }
        else if(infoResult == (int)WrapMat::RESULT::RECHECK){
            info.Color = cv::Scalar(0,0,255);
            info.ColorStr = "blue";
        }
        else{
            info.Color = cv::Scalar(0,255,0);
            info.ColorStr = "green";
        }
    }

    if(HAS_MASK(result, WrapMat::RESULT::NG)){
        wrapMat.ColorStr = "red";
        wrapMat.Result = (int)WrapMat::RESULT::NG;
    }
    else if(HAS_MASK(result, WrapMat::RESULT::RECHECK)){
        wrapMat.ColorStr = "blue";
        wrapMat.Result = (int)WrapMat::RESULT::RECHECK;
    }
    else if(HAS_MASK(result, WrapMat::RESULT::OK)){
        wrapMat.ColorStr = "green";
        wrapMat.Result = (int)WrapMat::RESULT::OK;
    }
}

void AppendDetectionLog(const WrapMat &wrapMat,
                        double vLower,
                        double vUpper,
                        bool enableLeakCheck,
                        bool enableBiasCheck,
                        double circleThreshold,
                        double biasThreshold,
                        double leakAreaThreshold)
{
    QDir dir;
    dir.mkpath("./logs/detection");

    const QString filename = "./logs/detection/" +
                             QDateTime::currentDateTime().toString("yyyyMMdd") +
                             ".log";
    QFile file(filename);
    if(!file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)){
        return;
    }

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);

    const QString now = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss.zzz");
    out << "[" << now << "]"
        << " camera=" << wrapMat.CameraIndex
        << " snap=" << wrapMat.SnapIndex
        << " result=" << ResultName(wrapMat.Result)
        << " color=" << QString::fromStdString(wrapMat.ColorStr)
        << " cost_ms=" << wrapMat.costTime
        << " infos=" << wrapMat.Infos.size()
        << " total_infos=" << wrapMat.TotalInfos.size()
        << "\n";
    out << "  classes_ok=" << ClassListText(WrapMat::getClassesOK())
        << " classes_recheck=" << ClassListText(WrapMat::getClassesRecheck())
        << "\n";
    out << "  thresholds v_lower=" << vLower
        << " v_upper=" << vUpper
        << " leak_enable=" << (enableLeakCheck ? 1 : 0)
        << " bias_enable=" << (enableBiasCheck ? 1 : 0)
        << " circle=" << circleThreshold
        << " bias=" << biasThreshold
        << " leak_area=" << leakAreaThreshold
        << "\n";

    int index = 0;
    for(const auto &info : wrapMat.Infos){
        out << "  info[" << index << "]"
            << " class=" << QString::fromStdString(info.Classes)
            << " class_id=" << info.ClassesID
            << " confidence=" << QString::number(info.confidence, 'f', 3)
            << " info_result=" << ResultName(GetInfoResult(info))
            << " color=" << QString::fromStdString(info.ColorStr)
            << " brightness=" << QString::number(info.Brightness, 'f', 2)
            << " cct=" << QString::number(info.CCT, 'f', 2)
            << " led_bias=" << QString::number(info.LED_Bias, 'f', 2)
            << " led_leak_area=" << QString::number(info.LED_LeakArea, 'f', 2)
            << " inner_ring_found=" << (info.LED_InnerRingFound ? 1 : 0)
            << " core_found=" << (info.LED_CoreFound ? 1 : 0)
            << " ring_center=(" << QString::number(info.LED_InnerRingCenter.x, 'f', 2)
            << "," << QString::number(info.LED_InnerRingCenter.y, 'f', 2) << ")"
            << " core_center=(" << QString::number(info.LED_CoreCenter.x, 'f', 2)
            << "," << QString::number(info.LED_CoreCenter.y, 'f', 2) << ")"
            << " ring_radius=" << QString::number(info.LED_InnerRingRadius, 'f', 2)
            << " core_radius=" << QString::number(info.LED_CoreRadius, 'f', 2)
            << " overlap=" << QString::number(info.OverLapRatio, 'f', 3)
            << " rect={" << RectText(info.rect) << "}"
            << "\n";
        ++index;
    }
    out << "\n";
}

}



std::string CvAlgrothim::InitRuntime(std::string onnxFile, std::string labelFile)
{
    try{
        auto res = DetectionInfer.LoadModel(onnxFile.c_str(),labelFile.c_str());
        if("OK" == res){
            isLoadInferOK = true;
            DetectionInfer.setThreshold(0.20, 0.20, 0.5);
        }
        else{
            isLoadInferOK = false;
        }
        return res;
    }
    catch(std::exception & e)
    {
        isLoadInferOK = false;
        return e.what();
    }
}

bool CvAlgrothim::ListImage(WrapMat & wrapMat, int Sel){
    static std::mutex mtx_lstMat;
    std::lock_guard<std::mutex> lck(mtx_lstMat);
    if(IMAGE_IN == Sel){
        listMat.push_back(wrapMat);
        return true;
    }
    else if(!listMat.empty()){
        wrapMat = listMat.front();
        listMat.pop_front();
        return true;
    }
    else{
        return false;
    }
}

// bool CvAlgrothim::isListImageEmpty(){
//     std::lock_guard<std::mutex> lck(mtx);
//     return listMat.empty();
// }

extern bool DebugMode;
void CvAlgrothim::InferImage(WrapMat &wrapMat)
{
   // auto wrapMat = wrapMat_;
    if(isLoadInferOK) {
        if(wrapMat.Image.empty()){
            FormHistory::Ins()->addInfo("Image is empty");
            //return wrapMat;
            return;
        }



        auto R1 = wrapMat.ROI_R1;
        auto C1 = wrapMat.ROI_C1;
        auto R2 = wrapMat.ROI_R2;
        auto C2 = wrapMat.ROI_C2;
        bool isCheckPart = ((C2 - C1) > 2) && ((R2 - R1) > 2);
        cv::Rect ROI = cv::Rect(C1,R1, (C2-C1) , (R2-R1));

        wrapMat.Infos.clear();
        wrapMat.TotalInfos.clear();
        wrapMat.Result = (int)WrapMat::RESULT::UNCHECK;

        std::vector<Detection> Result;
        try{
            //may be need clone?
            if(1 == wrapMat.Image.channels()){
                cv::Mat threeChannelImage;
                cv::cvtColor(wrapMat.Image, threeChannelImage, cv::COLOR_GRAY2BGR);
                wrapMat.Image = threeChannelImage.clone();
            }
            Result = DetectionInfer.Infer(wrapMat.Image, wrapMat.ROI_R1, wrapMat.ROI_C1, wrapMat.ROI_R2, wrapMat.ROI_C2);
        }catch(std::exception & error){
            FormHistory::Ins()->addInfo(QString::fromLocal8Bit(error.what()));
        }


        //ng?
        if(Result.empty()){
                wrapMat.ColorStr = "red";
                wrapMat.ResultStr = "NotFound";
                //return wrapMat;
                wrapMat.Result = (int)WrapMat::RESULT::NG;
        }
        else
        {
            //修改为最大的ROI区域


            for(auto & r : Result){
                WrapMat::Info info;
                info.Brightness = r.value[IDX_OF_V];
                info.CCT = r.value[IDX_OF_CCT];
                info.Classes =  r.className;
                info.ClassesID = r.class_id;
                info.rect = r.box;
                info.confidence = r.confidence;
                info.OverLapRatio = DLKit::OverlapAreaRatio(r.box,ROI);
                if((!isCheckPart) || (info.OverLapRatio > 0.30)){
                    wrapMat.Infos.push_back(info);
                }
                wrapMat.TotalInfos.push_back(info);
            }







            if(isCheckPart){
               //筛选出 Infos 里的vector 中.OverLaptRatio最大的那个，剩下的删除掉
               //也就是warpMat。Infos保留一个元素，如果没有那么就不管
                if (!wrapMat.Infos.empty()) {
                    auto maxOverlapIt = std::max_element(wrapMat.Infos.begin(), wrapMat.Infos.end(),
                                                         [](const WrapMat::Info &a, const WrapMat::Info &b) {
                                                             return a.OverLapRatio < b.OverLapRatio;
                                                         });
                    WrapMat::Info maxOverlapInfo = *maxOverlapIt;
                    wrapMat.Infos.clear();
                    wrapMat.Infos.push_back(maxOverlapInfo);
                }
            }

            for(auto & r : wrapMat.Infos){
                int infoResult = GetInfoResult(r);
                if(infoResult == (int)WrapMat::RESULT::RECHECK){
                    wrapMat.Result |= (int)(WrapMat::RESULT::RECHECK);
                    r.Color = cv::Scalar(0,0,255);
                    r.ColorStr = "blue";
                }
                else if(infoResult == (int)WrapMat::RESULT::NG){
                    wrapMat.Result |= (int)WrapMat::RESULT::NG;
                    r.Color = cv::Scalar(255,0,0);
                    r.ColorStr = "red";
                }
                else{
                    wrapMat.Result |= (int)WrapMat::RESULT::OK;
                    r.Color = cv::Scalar(0,255,0);
                    r.ColorStr = "green";
                }
            }


            int Value = GetSettingI(KEY_RECHECK_LED(wrapMat.CameraIndex));
            if((!!Value) && wrapMat.Infos.empty()){
                if(false == wrapMat.isRecheckImage){
                    wrapMat.ColorStr = "blue";
                    wrapMat.Result = (int)WrapMat::RESULT::RECHECK;
                }
                else
                {
                    if(DebugMode){
                        wrapMat.ColorStr = "blue";
                        wrapMat.Result = WrapMat::RESULT::RECHECK;
                    }
                    else
                    {
                        wrapMat.ColorStr = "red";
                        wrapMat.Result = WrapMat::RESULT::NG;
                    }
                }
            }
            //优先级 NG RECHECK OK
            else if(HAS_MASK(wrapMat.Result,WrapMat::RESULT::NG)){
                wrapMat.ColorStr = "red";
                wrapMat.Result = (int)WrapMat::RESULT::NG;
            }
            else if(HAS_MASK(wrapMat.Result,WrapMat::RESULT::RECHECK)){
                wrapMat.ColorStr = "blue";
                wrapMat.Result = (int)WrapMat::RESULT::RECHECK;
            }
            else if(wrapMat.Result==WrapMat::RESULT::OK){
                wrapMat.ColorStr = "green";
                wrapMat.Result = (int)WrapMat::RESULT::OK;
            }
            else{
                wrapMat.ColorStr = "red";
                wrapMat.Result = (int)WrapMat::RESULT::NG;
            }
        }

        //qt bug? if qDebug() it run well?
        getCCTAndBrightness(wrapMat);
        ApplyLightOffBrightnessOverride(wrapMat);

    }

    return;
    //return wrapMat;
}


std::vector<std::string> CvAlgrothim::getDetectionClasses()
{
    if(isFirstInit){
        isFirstInit = false;
        DectectionClasses = DetectionInfer.getClassesName();
    }
    return DectectionClasses;
}


std::vector<std::string> CvAlgrothim::getSegmetionClasses()
{
    return segInfer.getClassesName();
}

struct RGBVInfo{
    int V = 0;
    int VValue = 0;
    int CCT = 0;
    int R = 0;
    int G = 0;
    int B = 0;
};

// 方案1：使用 find 方法（推荐）
int rgbtoCCT(int r, int g, int b) {
    int rgb = ((r&0xFF) << 16) | ((g&0xFF) << 8) | (b&0xFF);
    static std::unordered_map<int,int> maprgb;
    
    auto it = maprgb.find(rgb);
    if (it == maprgb.end()) {
        it = maprgb.emplace(rgb, (int)DLKit::RGBToCCT(r,g,b)).first;
    }
    return it->second;
}


void CvAlgrothim::getCCTAndBrightness(WrapMat &wrapMat)
{
    using namespace cv;
    unsigned long long r = 1;
    unsigned long long g = 1;
    unsigned long long b = 1;
    unsigned long long v = 0;
    unsigned long long countV = 0;
    unsigned long long countRGB = 0;

    //w171 h215 (0,820)
    for(auto & info : wrapMat.Infos)
    {

        cv::Mat HSVImage;
        int wMore = info.rect.width+info.rect.x - wrapMat.Image.cols;
        int hMore = info.rect.height+info.rect.y - wrapMat.Image.rows;
        if(wMore > 0){
            info.rect.width -= wMore;
        }
        if(hMore > 0){
            info.rect.height -= hMore;
        }
        if(info.rect.x < 0){
            info.rect.x = 0;
        }
        if(info.rect.y < 0){
            info.rect.y = 0;
        }


        std::vector<RGBVInfo> RGBVCount;
        RGBVCount.resize(256);
        std::unordered_map<int,int> cctCount;
        try{
            auto RoiImg = wrapMat.Image(info.rect);
            cv::Mat MeanedImage;
            cv::medianBlur(RoiImg, MeanedImage,5);

            cv::cvtColor(MeanedImage,HSVImage, cv::COLOR_BGR2HSV);
            int w = HSVImage.cols;
            int h = HSVImage.rows;
            double radius = w<h?(w-2)/2.0: (h-2) /2.0;
            double radiusOut = 0.90*radius;
            double radiusIn = 0.78*radius;
            double cx = HSVImage.cols/2.0;
            double cy = HSVImage.rows/2.0;

            //低于12的亮度不计入 cct，高于250的亮度不计入 cct
            //但是亮度要计入
            cv::Point point_val;
            for (int rIdx = 0; rIdx < HSVImage.rows; rIdx++) {
                for (int cIdx = 0; cIdx < HSVImage.cols; cIdx++) {
                    //计算半径内的数据就行
                    double d = std::sqrt((cx-cIdx)*(cx-cIdx)+(cy-rIdx)*(cy-rIdx));
                    if((d<radiusOut) && (d>=radiusIn)) {
                        point_val.x = cIdx;
                        point_val.y = rIdx;
                        //auto VValue = HSVImage.at<cv::Vec3b>(i, j)[2];
                        auto VValue = HSVImage.at<cv::Vec3b>(rIdx, cIdx)[2];
                        if((VValue > 2) && (VValue <= 255))
                        {
                            v+=VValue;
                            countV++;
                        }
                        if((VValue > 16) && (VValue < 254))
                        {
                            int pb = RoiImg.at<Vec3b>(cv::Point(point_val))[0];
                            int pg = RoiImg.at<Vec3b>(cv::Point(point_val))[1];
                            int pr = RoiImg.at<Vec3b>(cv::Point(point_val))[2];

                            b += RoiImg.at<Vec3b>(cv::Point(point_val))[0];
                            g += RoiImg.at<Vec3b>(cv::Point(point_val))[1];
                            r += RoiImg.at<Vec3b>(cv::Point(point_val))[2];
                            countRGB++;

                            RGBVCount[VValue].V++;
                            RGBVCount[VValue].B += b;
                            RGBVCount[VValue].G += g;
                            RGBVCount[VValue].R += r;
                            RGBVCount[VValue].VValue += VValue;
                            cctCount[DLKit::RGBToCCT(pr,pg,pb)] += 1;
                        }
                    }
                }
            }

#if 1

            std::sort(RGBVCount.begin(), RGBVCount.end(), [=](RGBVInfo a, RGBVInfo b){return (a.V > b.V);});
            // 先找到最大计数值
            auto maxCount = std::max_element(cctCount.begin(), cctCount.end(),
                                             [](const auto& a, const auto& b) {
                                                 return a.second < b.second;
                                             })->second;

            // 收集所有具有最大计数值的CCT
            std::vector<int> maxCCTs;
            for (const auto& pair : cctCount) {
                if (pair.second == maxCount) {
                    maxCCTs.push_back(pair.first);
                }
            }

            // 如果需要这些CCT的平均值
            info.CCT = 0;
            if (!maxCCTs.empty()) {
                double avgCCT = std::accumulate(maxCCTs.begin(), maxCCTs.end(), 0.0) / maxCCTs.size();
                info.CCT = avgCCT ;
            }




            int rangeStart = 0;
            int rangeEnd = 5;
            int rgbCnt = 0;
            int vAccumate = 0;
            for(int index = rangeStart; index < rangeEnd; index++){
                if(RGBVCount[index].V > 0 ){
                    rgbCnt += RGBVCount[index].V;
                    vAccumate += RGBVCount[index].VValue;
                }
            }
            if(rgbCnt > 0){
                int Vvalue = (1.0*vAccumate) / rgbCnt;
                info.Brightness = Vvalue;
            }
            else{
                info.Brightness = 0;
            }

#else
            if(countRGB > 0){
                r = (1.0*r)/countRGB;
                g = (1.0*g)/countRGB;
                b = (1.0*b)/countRGB;
                info.CCT = DLKit::RGBToCCT(r,g,b);
            }
            else
            {
                info.CCT = 0.0;
            }
            if(countV > 0){
                info.Brightness = (1.0*v)/countV;
            }else
            {
                info.Brightness = 0;
            }
#endif
        }
        catch(cv::Exception & e) {
            (void)e;
            QString Info = QString::fromLocal8Bit(e.what()) + "x " + QString::number(info.rect.x) + " y " + QString::number(info.rect.y) +  " " + QString::number(info.rect.width) + " y " + QString::number(info.rect.height) ;
            FormHistory::Ins()->addInfo(Info);
        }
    }
}

/**
 * @brief 执行完整的检测流程：YOLO推理 + 亮度检测 + 漏光检测
 * @param wMat 图像数据封装对象，包含图像、ROI、检测结果等信息
 * @param Handle Halcon窗口句柄，用于显示检测过程
 * 
 * 检测流程：
 * 1. YOLO目标检测 → 基础分类（OK/NG/RECHECK）
 * 2. 亮度检测 → 可能升级为NG或RECHECK
 * 3. 漏光检测 → 仅在结果为OK时执行，可能降级为NG
 * 
 * 最终结果优先级：NG > RECHECK > OK
 */
void CvAlgrothim::runCheck(WrapMat &wMat,  HalconCpp::HTuple Handle)
{
    std::lock_guard<std::mutex> inferLock(mtx_Infer);
    // 前置检查：推理引擎是否就绪
    if(!isLoadInferOK){
        FormHistory::Ins()->addInfo(tr("data is not ready"));
        return;
    }else if(wMat.Image.empty()){
        // 图像为空，直接标记为NG
        FormHistory::Ins()->addInfo(tr("image is empty can not infer"));
        wMat.Result |= WrapMat::RESULT::NG;
        return;
    }
    
    // 获取相机索引并校验
    int mapIdx = wMat.CameraIndex;
    CHECK_INDEX(mapIdx);
    
    // 从配置中读取ROI区域坐标（检测感兴趣区域）
    double R1 = GetPrjD(KEY_RECT1_R1(mapIdx));  // ROI左上角行坐标
    double R2 = GetPrjD(KEY_RECT1_R2(mapIdx));  // ROI右下角行坐标
    double C1 = GetPrjD(KEY_RECT1_C1(mapIdx));  // ROI左上角列坐标
    double C2 = GetPrjD(KEY_RECT1_C2(mapIdx));  // ROI右下角列坐标
    
    // 保存ROI坐标到WrapMat对象，供后续使用
    wMat.ROI_R1 = R1;
    wMat.ROI_C1 = C1;
    wMat.ROI_R2 = R2;
    wMat.ROI_C2 = C2;

    // ========== 第一步：YOLO目标检测推理 ==========
    // 在ROI区域内进行目标检测，识别LED类别（OK类/NG类/复检类）
    // 结果存储在 wMat.Infos 中，每个Info包含：类别、置信度、边界框、亮度、色温等
    InferImage(wMat);
    ApplyLightOffBrightnessOverride(wMat);

    // ========== 第二步：亮度检测 ==========
    // 读取亮度阈值配置
    double VLower = GetSettingD(KEY_V_LOWER(mapIdx));  // 亮度下限（默认60）
    double VUpper = GetSettingD(KEY_V_UPPER(mapIdx));  // 亮度上限（默认200）
    
    // 遍历所有检测到的目标，进行亮度判定
    for(auto & info : wMat.Infos){
        // 只有当前结果不是NG时才进行亮度检测（NG优先级最高，无需再检测）
        if(!HAS_MASK(WrapMat::RESULT::NG, wMat.Result)){
            // 亮度过高 → 标记为NG（不良品）
            if(info.Brightness > VUpper){
                info.Classes += tr(" bright").toStdString();  // 添加"bright"标签
                info.ColorStr = "red";                        // 显示颜色：红色
                wMat.ColorStr = "red";
                wMat.Result |= WrapMat::RESULT::NG;          // 结果OR NG标志位
            }
            // 亮度过低 → 标记为RECHECK（需要复检）
            else if(info.Brightness < VLower){
                info.Classes += tr(" dark").toStdString();    // 添加"dark"标签
                info.ColorStr = "blue";                       // 显示颜色：蓝色
                wMat.ColorStr = "blue";
                wMat.Result |= WrapMat::RESULT::RECHECK;     // 结果OR RECHECK标志位
            }
            // 亮度正常 → 保持YOLO推理的原始结果
        }
    }

    // ========== 第三步：漏光检测（仅在结果为OK时执行） ==========
    // 触发条件：
    // 1. 当前结果必须为OK（NG和RECHECK不需要漏光检测）
    // 2. 漏光或偏心检测任一开关开启（0表示开启，注意反逻辑）
    bool enableLeakCheck = (0 == GetSettingI(KEY_ISCHECKLEAK(mapIdx)));
    enableLeakCheck = enableLeakCheck && !IsLeakSkippedByColumn(mapIdx, wMat.SnapIndex);
    bool enableBiasCheck = (0 == GetSettingI(KEY_ISCHECKBIAS(mapIdx)));
    enableBiasCheck = enableBiasCheck && !IsLeakSkippedByColumn(mapIdx, wMat.SnapIndex);
    double circleThreshold = GetSettingD(KEY_LEAK_CIRCLE_THRES(mapIdx));
    double checkPercent = GetSettingD(KEY_LEAK_CIRCLE_PERCENT(mapIdx));
    double biasThreshold = GetSettingD(KEY_LEDBIAS(mapIdx));
    double leakAreaThreshold = GetSettingD(KEY_LEAKAREA_THRES(mapIdx));
    if((WrapMat::RESULT::OK == wMat.Result) && (enableLeakCheck || enableBiasCheck)){
        // 准备漏光检测参数
        CheckLeakPara Para;
        Para.winHandle = Handle;
        Para.EnableLeakCheck = enableLeakCheck;
        Para.EnableBiasCheck = enableBiasCheck;
        // RGB阈值：用于分割亮区域（默认200）
        Para.CircleThreshold = circleThreshold;
        if(checkPercent > 0.0 && checkPercent <= 1.0){
            Para.CheckPercent = checkPercent;
        }
        // LED偏心距离阈值：LED中心与透镜中心的最大允许偏差（默认12像素）
        Para.DistanceThreshold = biasThreshold;
        // 漏光面积阈值：超过此面积判定为漏光NG（默认300像素²）
        Para.LeakAreaThreshold = leakAreaThreshold;
        
        // 执行漏光检测（Halcon算法）
        // 检测内容：1. LED是否存在  2. LED是否偏心  3. 是否有漏光
        // 如果检测到问题，会在CheckLeak内部将wMat.Result标记为NG
        CheckLeak(wMat, Para);
    }
    AppendDetectionLog(wMat,
                       VLower,
                       VUpper,
                       enableLeakCheck,
                       enableBiasCheck,
                       circleThreshold,
                       biasThreshold,
                       leakAreaThreshold);
    // QString Info = "find A " + QString::number(wMat.Infos.size()) ;//+ " part " + QString::number(isCheckPart);
    // FormHistory::Ins()->addInfo(Info);
}

void CvAlgrothim::runCheckForBatch(WrapMat &wMat, HalconCpp::HTuple Handle)
{
    runCheck(wMat, Handle);
}

bool CvAlgrothim::isBufferEmpty(int mapIdx)
{
    if(!isValidMapIdx(mapIdx)){
        return true;
    }
    //bug check two channels
    return hasBuffer[mapIdx];
}


std::string FixedPrecesion(double value){
    char msg[32];
    sprintf_s(msg,"%.2lf", value);
    return msg;
}

static void WriteInfoLine(HalconCpp::HTuple handle, double col, const std::string &text)
{
    HalconCpp::HTuple row, currentCol;
    HalconCpp::NewLine(handle);
    HalconCpp::GetTposition(handle, &row, &currentCol);
    HalconCpp::SetTposition(handle, row, col);
    HalconCpp::WriteString(handle, text.c_str());
}

void CvAlgrothim::DispResult( WrapMat & Image, HALLabel *label, bool isShowResult)
{
    int mapIdx = Image.CameraIndex;
    if(!isValidMapIdx(mapIdx)){
        return;
    }
    if(nullptr == label){
        qDebug() << "can not display with null label";
        return;
    }
    HalconCpp::HObject hLine1, hLine2 , hROI;
    // char msg[256];
    try{

        double R1 = GetPrjD(KEY_RECT1_R1(mapIdx));
        double R2 = GetPrjD(KEY_RECT1_R2(mapIdx));
        double C1 = GetPrjD(KEY_RECT1_C1(mapIdx));
        double C2 = GetPrjD(KEY_RECT1_C2(mapIdx));
        HalconCpp::GenRectangle1(&hROI,R1,C1,R2,C2);
        auto & Handle = label->GetHandle();
        SetDraw(Handle,"margin");
        std::string InfoClasses;
        if(isShowResult){
            //显示处理结果, 并不复制图片
            HalconCpp::SetColor(Handle, "cyan");
            HalconCpp::DispObj(hROI,Handle);

            for(auto & info : Image.Infos){
                // QString StrResult;
                std::string StrResult;
                R1 = info.rect.y;
                C1 = info.rect.x;
                R2 = info.rect.y + info.rect.height;
                C2 = info.rect.x + info.rect.width;
                HalconCpp::GenRectangle1(&hROI,R1,C1,R2,C2);
                HalconCpp::SetColor(Handle, DisplayInfoColor(info));
                HalconCpp::DispObj(hROI,Handle);

                HalconCpp::HTuple Row,Col;
                InfoClasses = info.Classes;
                //StrResult = QString::fromStdString(info.Classes) + ":" + QString::number(info.confidence,'f',2);
                StrResult = info.Classes + ":" + FixedPrecesion(info.confidence);
                HalconCpp::SetTposition(Handle,R1+1,C1+1);
                HalconCpp::WriteString(Handle,StrResult.c_str());
                //StrResult = "V:"+QString::number((int)info.Brightness);
                StrResult = "V:"+std::to_string((int)info.Brightness);
                WriteInfoLine(Handle, C1+1, StrResult);
                StrResult = "C:"+std::to_string((int)info.CCT);
                WriteInfoLine(Handle, C1+1, StrResult);
                if(info.LED_Bias > 0.0){
                    WriteInfoLine(Handle, C1+1, "Bias:"+FixedPrecesion(info.LED_Bias));
                }
                if(info.LED_LeakArea > 0.0){
                    WriteInfoLine(Handle, C1+1, "Leak:"+FixedPrecesion(info.LED_LeakArea));
                }
            }

            Image.ResultStr = QString::fromStdString(InfoClasses);
            HalconCpp::SetColor(Handle, Image.ColorStr.c_str());
            HalconCpp::SetTposition(Handle,10,10);
            //QString Title = tr("Checking LED Number is ") + QString::number(Image.SnapIndex) + tr(" and cost time is ") + QString::number(Image.costTime) + "ms";
            std::string Title = std::string("Checking LED Number is ") + std::to_string(Image.SnapIndex) + std::string(" and cost time is ") + std::to_string(Image.costTime) + "ms";
            HalconCpp::WriteString(Handle,Title.c_str());

            // Draw pink rectangles for skipped columns
            if(IsLeakSkippedByColumn(mapIdx, Image.SnapIndex)){
                HalconCpp::SetColor(Handle, "magenta");
                for(auto & info : Image.Infos){
                    R1 = info.rect.y;
                    C1 = info.rect.x;
                    R2 = info.rect.y + info.rect.height;
                    C2 = info.rect.x + info.rect.width;
                    HalconCpp::GenRectangle1(&hROI,R1,C1,R2,C2);
                    HalconCpp::DispObj(hROI,Handle);
                }
            }
        }
        else if(!Image.Image.empty())
        {
            {
                double r1 = Image.Image.rows / 2;
                double c1 = 0;
                double r2 = r1;
                double c2 = Image.Image.cols;
                HalconCpp::GenRegionLine(&hLine1,r1,c1,r2,c2);
            }

            {
                double r1 = 0;
                double c1 = Image.Image.cols / 2;
                double r2 = Image.Image.rows;
                double c2 = c1;
                HalconCpp::GenRegionLine(&hLine2,r1,c1,r2,c2);
            }

            HalconCpp::SetColor(Handle, "red");
            HalconCpp::DispObj(hLine1,Handle);
            HalconCpp::DispObj(hLine2,Handle);
            HalconCpp::SetColor(Handle, "cyan");
            HalconCpp::DispObj(hROI,Handle);


#if 0
            for(auto & info : Image.Infos){
                QString StrResult;
                R1 = info.rect.y;
                C1 = info.rect.x;
                R2 = info.rect.y + info.rect.height;
                C2 = info.rect.x + info.rect.width;
                HalconCpp::GenRectangle1(&hROI,R1,C1,R2,C2);
                HalconCpp::SetColor(Handle, DisplayInfoColor(info));
                HalconCpp::DispObj(hROI,Handle);

                HalconCpp::HTuple Row,Col;
                StrResult = QString::fromStdString(info.Classes) + ":" + QString::number(info.confidence,'f',2);
                HalconCpp::SetTposition(Handle,R1+1,C1+1);
                HalconCpp::WriteString(Handle,StrResult.toStdString().c_str());
                StrResult = "V:"+QString::number((int)info.Brightness);
                HalconCpp::NewLine(Handle);
                HalconCpp::GetTposition(Handle, &Row, &Col);
                HalconCpp::SetTposition(Handle, Row,C1+1);
                HalconCpp::WriteString(Handle,StrResult.toStdString().c_str());
                StrResult = "C:"+QString::number((int)info.CCT);
                HalconCpp::NewLine(Handle);
                HalconCpp::GetTposition(Handle, &Row, &Col);
                HalconCpp::SetTposition(Handle, Row,C1+1);
                HalconCpp::WriteString(Handle,StrResult.toStdString().c_str());
            }
#else


            for(auto & info : Image.Infos){
                // QString StrResult;
                std::string StrResult;
                R1 = info.rect.y;
                C1 = info.rect.x;
                R2 = info.rect.y + info.rect.height;
                C2 = info.rect.x + info.rect.width;
                HalconCpp::GenRectangle1(&hROI,R1,C1,R2,C2);
                //HalconCpp::SetColor(Handle, "green");
                HalconCpp::SetColor(Handle, info.ColorStr.c_str());
                HalconCpp::DispObj(hROI,Handle);

                HalconCpp::HTuple Row,Col;
                InfoClasses = info.Classes;
                //StrResult = QString::fromStdString(info.Classes) + ":" + QString::number(info.confidence,'f',2);
                StrResult = info.Classes + ":" + FixedPrecesion(info.confidence);
                HalconCpp::SetTposition(Handle,R1+1,C1+1);
                HalconCpp::WriteString(Handle,StrResult.c_str());
                //StrResult = "V:"+QString::number((int)info.Brightness);
                StrResult = "V:"+std::to_string((int)info.Brightness);
                WriteInfoLine(Handle, C1+1, StrResult);
                StrResult = "C:"+std::to_string((int)info.CCT);
                WriteInfoLine(Handle, C1+1, StrResult);
                if(info.LED_Bias > 0.0){
                    WriteInfoLine(Handle, C1+1, "Bias:"+FixedPrecesion(info.LED_Bias));
                }
                if(info.LED_LeakArea > 0.0){
                    WriteInfoLine(Handle, C1+1, "Leak:"+FixedPrecesion(info.LED_LeakArea));
                }
            }

            // Draw pink rectangles for skipped columns
            if(IsLeakSkippedByColumn(mapIdx, Image.SnapIndex)){
                HalconCpp::SetColor(Handle, "magenta");
                for(auto & info : Image.Infos){
                    R1 = info.rect.y;
                    C1 = info.rect.x;
                    R2 = info.rect.y + info.rect.height;
                    C2 = info.rect.x + info.rect.width;
                    HalconCpp::GenRectangle1(&hROI,R1,C1,R2,C2);
                    HalconCpp::DispObj(hROI,Handle);
                }
            }

#endif
        }
    }
    catch(std::exception & e){
        FormHistory::Ins()->addInfo(e.what());
    }
    catch(HalconCpp::HException & e){
        FormHistory::Ins()->addInfo(tr("Error to drawing"));
    }
}



void CvAlgrothim::DispImage(const WrapMat & Image, HALLabel *label)
{
    int mapIdx = Image.CameraIndex;
    if(!isValidMapIdx(mapIdx)){
        return;
    }
    if(nullptr == label){
        return;
    }
    HalconCpp::HObject hROI, hObj;
    try{
        HALKit::MatToHObj(Image.Image,hObj);
        double R1 = GetPrjD(KEY_RECT1_R1(mapIdx));
        double R2 = GetPrjD(KEY_RECT1_R2(mapIdx));
        double C1 = GetPrjD(KEY_RECT1_C1(mapIdx));
        double C2 = GetPrjD(KEY_RECT1_C2(mapIdx));
        HalconCpp::GenRectangle1(&hROI,R1,C1,R2,C2);
        auto Handle = label->GetHandle();
        label->dispObject(hObj, false, false);
        HalconCpp::SetColor(Handle, "cyan");
        HalconCpp::DispObj(hROI,Handle);
    }
    catch(std::exception & e){
        std::string ErrorInfo = std::string(" 相机异常，是否连接错误？") + std::to_string(1+mapIdx) + e.what();
        THROW(ErrorInfo);
    }
}




static void StoreResultInfo(WrapMat & wMat, int mapIdx)
{
    if((wMat.SnapIndex >= 0) && (wMat.SnapIndex < static_cast<int>(Machine::Ins()->ResultInfoBuffer[mapIdx].size())))
    {
        Machine::Ins()->ResultInfoBuffer[mapIdx].at(wMat.SnapIndex) = wMat;
    }
}

bool CvAlgrothim::tryTakeResult(WrapMat &wrapMat)
{
    std::lock_guard<std::mutex> lck(mtx_Result);
    if(lst_Result.empty()){
        return false;
    }
    wrapMat = std::move(lst_Result.front());
    lst_Result.pop_front();
    return true;
}

void CheckDecideResult(WrapMat & wMat,int mapIdx){
    //记录结果,只有Check才需要记录 Display只是显示，不需要记录
    //防止溢出
    if(WrapMat::CameraResults().size() <= mapIdx){
        WrapMat::CameraResults().resize(1+mapIdx);
    }

    if(HAS_MASK(WrapMat::RESULT::RECHECK, wMat.Result)){
        WrapMat::CameraResults().at(mapIdx) |=  WrapMat::RESULT::RECHECK;
    }
    else if(HAS_MASK(WrapMat::RESULT::NG, wMat.Result)){
        WrapMat::CameraResults().at(mapIdx) |=  WrapMat::RESULT::NG;
    }
    else if(HAS_MASK(WrapMat::RESULT::OK, wMat.Result)){
        WrapMat::CameraResults().at(mapIdx) |=  WrapMat::RESULT::OK;
    }

    if(HAS_MASK(WrapMat::RESULT::RECHECK, wMat.Result) && !HAS_MASK(WrapMat::RESULT::NG, wMat.Result)){
        wMat.isNeedCheck = true;
    }

    StoreResultInfo(wMat, mapIdx);
}


#if 1

//查不出来的bug
//qt 多线程多bug?
unsigned int threadForInfer(void *p){
    CvAlgrothim * pDlg = reinterpret_cast<CvAlgrothim*>(p);
    pDlg->_run();
    return 0;
}


void CvAlgrothim::run(){
    auto  Handle = (HANDLE)_beginthreadex(nullptr, 0, threadForInfer, this, 0, 0);
    ///SetThreadAffinityMask(Handle, CoreAffinity);
}



void CvAlgrothim::_run(){
    //"OK"
    auto res = InitRuntime();
    if("OK" == res){
        // cv::Mat Image(640,640, CV_8UC3,cv::Scalar(114,114,114));
        // DetectionInfer.Infer(Image);

        QString Info = "load file ok " + QString::number(listMat.size());
        FormHistory::Ins()->addInfo(Info);
    }
    WrapMat wMat;
    while(!globalStop){
        //while(!isListImageEmpty()){
        while(true){
            //deal with algrothim
            //相当于重复判定了两遍
            bool isOK = ListImage(wMat, IMAGE_OUT);
            if(isOK){
                //如果有图片，则一直循环，不sleep
                try{
                    int mapIdx = wMat.CameraIndex;
                    CHECK_INDEX(mapIdx);



                    if(wMat.Image.empty()){
                        wMat.Image = cv::Mat(1280,1024,CV_8UC3, cv::Scalar(127,127,128));
                        throw std::exception(" empty image ");
                    }



                    hasBuffer[mapIdx] = true;
                    auto StartTick = clock64();
                    HALLabel *window = wMat.WinHandle().at(wMat.CameraIndex);
                    auto windowLock = window->lockWindow();
                    DispImage(wMat, window);

                    runCheck(wMat, window->GetHandle());


                    // QString Info = "find " + QString::number(wMat.Infos.size()) ;//+ " part " + QString::number(isCheckPart);
                    // FormHistory::Ins()->addInfo(Info);

                    wMat.costTime = clock64()-StartTick;

                    if("Display" == wMat.SnapDestination){
                        DispResult(wMat, window, false);
                        StoreResultInfo(wMat, mapIdx);
                    }
                    else
                    {
                        DispResult(wMat, window, true);
                        CheckDecideResult(wMat, mapIdx);
                    }


                }catch(std::exception & error){
                    wMat.Result = (int)WrapMat::RESULT::NG;
                    FormHistory::Ins()->addInfo(QString::fromLocal8Bit(error.what()));
                    FormHistory::Ins()->addInfo(tr("因为硬件错误，将标记灯板异常，请检查接线"));
                }
                catch(HalconCpp::HException & error){
                    wMat.Result = (int)WrapMat::RESULT::NG;
                    HalconCpp::HTuple Error;
                    error.ToHTuple(&Error);
                    FormHistory::Ins()->addInfo(QString::fromLocal8Bit(Error.ToString().Text()));
                    FormHistory::Ins()->addInfo(tr("因为硬件错误，将标记灯板异常，请检查接线"));
                }

                //不能使用Qt的这个信号槽，原因是信号槽是异步的，下面这个删除以后就bug了
                // emit dxfCheckResult(wMat);
                {
                    std::lock_guard<std::mutex> lck(mtx_Result);
                    lst_Result.push_back(wMat);
                }

            }//end isok
            else{
                Sleep(1);
                hasBuffer[0] = false;
                hasBuffer[1] = false;
            }
        }
    }
}

#else

void CvAlgrothim::run(){
    //"OK"
    auto res = InitRuntime();
    if("OK" == res){
        //一个奇怪的bug，必须先检测一次
        cv::Mat Image(640,640, CV_8UC3,cv::Scalar(114,114,114));
        DetectionInfer.Infer(Image);
        FormHistory::Ins()->addInfo(QString::fromStdString(res));
    }
    while(!globalStop){
        while(!listMat.empty()){
            //deal with algrothim
            auto & wMat = listMat.front();

            try{
                int mapIdx = wMat.CameraIndex;
                CHECK_INDEX(mapIdx);
                hasBuffer[mapIdx] = true;
                auto StartTick = clock64();
                HALLabel *window = wMat.WinHandle().at(wMat.CameraIndex);
                auto windowLock = window->lockWindow();
                runCheck(wMat, window->GetHandle());
                DispImage(wMat, window);
                wMat.costTime = clock64()-StartTick;
                if("Display" == wMat.SnapDestination){
                    DispResult(wMat, window, false);
                    StoreResultInfo(wMat, mapIdx);
                }
                else
                {
                    DispResult(wMat, window, true);
                    CheckDecideResult(wMat, mapIdx);
                }
                window->FlushBuffer();

            }catch(std::exception & error){
                qDebug() << error.what();
                FormHistory::Ins()->addInfo(QString::fromLocal8Bit(error.what()));
            }
            //for dxf result display
            emit dxfCheckResult(wMat);


            std::lock_guard<std::mutex> lck(mtx);
            listMat.pop_front();
        }
        hasBuffer[0] = false;
        hasBuffer[1] = false;
        Sleep(1);
    }
}

#endif

// void CvAlgrothim::addMat(const WrapMat &wMat){
//     std::lock_guard<std::mutex> lck(mtx);
//     listMat.push_back(wMat);
// }





#if 1

// Chapter: XLD / Creation
// Short Description: Creates an arrow shaped XLD contour.
void gen_arrow_contour_xld (HObject *ho_Arrow, HTuple hv_Row1, HTuple hv_Column1,
                           HTuple hv_Row2, HTuple hv_Column2, HTuple hv_HeadLength, HTuple hv_HeadWidth)
{

    // Local iconic variables
    HObject  ho_TempArrow;

    // Local control variables
    HTuple  hv_Length, hv_ZeroLengthIndices, hv_DR;
    HTuple  hv_DC, hv_HalfHeadWidth, hv_RowP1, hv_ColP1, hv_RowP2;
    HTuple  hv_ColP2, hv_Index;

    //This procedure generates arrow shaped XLD contours,
    //pointing from (Row1, Column1) to (Row2, Column2).
    //If starting and end point are identical, a contour consisting
    //of a single point is returned.
    //
    //input parameteres:
    //Row1, Column1: Coordinates of the arrows' starting points
    //Row2, Column2: Coordinates of the arrows' end points
    //HeadLength, HeadWidth: Size of the arrow heads in pixels
    //
    //output parameter:
    //Arrow: The resulting XLD contour
    //
    //The input tuples Row1, Column1, Row2, and Column2 have to be of
    //the same length.
    //HeadLength and HeadWidth either have to be of the same length as
    //Row1, Column1, Row2, and Column2 or have to be a single element.
    //If one of the above restrictions is violated, an error will occur.
    //
    //
    //Init
    GenEmptyObj(&(*ho_Arrow));
    //
    //Calculate the arrow length
    DistancePp(hv_Row1, hv_Column1, hv_Row2, hv_Column2, &hv_Length);
    //
    //Mark arrows with identical start and end point
    //(set Length to -1 to avoid division-by-zero exception)
    hv_ZeroLengthIndices = hv_Length.TupleFind(0);
    if (0 != (int(hv_ZeroLengthIndices!=-1)))
    {
        hv_Length[hv_ZeroLengthIndices] = -1;
    }
    //
    //Calculate auxiliary variables.
    hv_DR = (1.0*(hv_Row2-hv_Row1))/hv_Length;
    hv_DC = (1.0*(hv_Column2-hv_Column1))/hv_Length;
    hv_HalfHeadWidth = hv_HeadWidth/2.0;
    //
    //Calculate end points of the arrow head.
    hv_RowP1 = (hv_Row1+((hv_Length-hv_HeadLength)*hv_DR))+(hv_HalfHeadWidth*hv_DC);
    hv_ColP1 = (hv_Column1+((hv_Length-hv_HeadLength)*hv_DC))-(hv_HalfHeadWidth*hv_DR);
    hv_RowP2 = (hv_Row1+((hv_Length-hv_HeadLength)*hv_DR))-(hv_HalfHeadWidth*hv_DC);
    hv_ColP2 = (hv_Column1+((hv_Length-hv_HeadLength)*hv_DC))+(hv_HalfHeadWidth*hv_DR);
    //
    //Finally create output XLD contour for each input point pair
    {
        HTuple end_val45 = (hv_Length.TupleLength())-1;
        HTuple step_val45 = 1;
        for (hv_Index=0; hv_Index.Continue(end_val45, step_val45); hv_Index += step_val45)
        {
            if (0 != (int(HTuple(hv_Length[hv_Index])==-1)))
            {
                //Create_ single points for arrows with identical start and end point
                GenContourPolygonXld(&ho_TempArrow, HTuple(hv_Row1[hv_Index]), HTuple(hv_Column1[hv_Index]));
            }
            else
            {
                //Create arrow contour
                GenContourPolygonXld(&ho_TempArrow, ((((HTuple(hv_Row1[hv_Index]).TupleConcat(HTuple(hv_Row2[hv_Index]))).TupleConcat(HTuple(hv_RowP1[hv_Index]))).TupleConcat(HTuple(hv_Row2[hv_Index]))).TupleConcat(HTuple(hv_RowP2[hv_Index]))).TupleConcat(HTuple(hv_Row2[hv_Index])),
                                     ((((HTuple(hv_Column1[hv_Index]).TupleConcat(HTuple(hv_Column2[hv_Index]))).TupleConcat(HTuple(hv_ColP1[hv_Index]))).TupleConcat(HTuple(hv_Column2[hv_Index]))).TupleConcat(HTuple(hv_ColP2[hv_Index]))).TupleConcat(HTuple(hv_Column2[hv_Index])));
            }
            ConcatObj((*ho_Arrow), ho_TempArrow, &(*ho_Arrow));
        }
    }
    return;
}

static void DisplayLedCoreMeasurement(const LedCoreInspection::Result &measurement,
                                      HalconCpp::HTuple windowHandle,
                                      bool isNG)
{
    using namespace HalconCpp;
    try{
        HObject ring;
        HObject ringCenter;
        HObject core;
        HObject coreCenter;
        HObject arrow;

        SetDraw(windowHandle, "margin");
        SetColor(windowHandle, "cyan");
        GenCircle(&ring, measurement.ringCenter.y, measurement.ringCenter.x,
                  measurement.ringRadius);
        DispObj(ring, windowHandle);

        SetColor(windowHandle, "yellow");
        GenCrossContourXld(&ringCenter, measurement.ringCenter.y, measurement.ringCenter.x,
                           18, 0.785398);
        DispObj(ringCenter, windowHandle);

        if(measurement.coreFound){
            SetColor(windowHandle, "magenta");
            GenCircle(&core, measurement.coreCenter.y, measurement.coreCenter.x,
                      (std::max)(2.0, measurement.coreRadius));
            DispObj(core, windowHandle);

            SetColor(windowHandle, isNG ? "red" : "green");
            GenCrossContourXld(&coreCenter, measurement.coreCenter.y, measurement.coreCenter.x,
                               12, 0.785398);
            DispObj(coreCenter, windowHandle);
            gen_arrow_contour_xld(&arrow,
                                  measurement.coreCenter.y, measurement.coreCenter.x,
                                  measurement.ringCenter.y, measurement.ringCenter.x,
                                  6, 6);
            DispObj(arrow, windowHandle);
        }

        SetColor(windowHandle, isNG ? "red" : "orange");
        for(const auto &contour : measurement.leakContours){
            if(contour.size() < 2){
                continue;
            }
            HTuple rows;
            HTuple columns;
            for(const cv::Point &point : contour){
                rows = rows.TupleConcat(point.y);
                columns = columns.TupleConcat(point.x);
            }
            HObject leakContour;
            GenContourPolygonXld(&leakContour, rows, columns);
            DispObj(leakContour, windowHandle);
        }
        SetDraw(windowHandle, "fill");
    }
    catch(HalconCpp::HException &error){
        (void)error;
    }
}

std::string CvAlgrothim::CheckLeak(WrapMat & wMat,CheckLeakPara &checkLeakPara)
{
    std::string ErrorInfo = "OK";
    using namespace HalconCpp;
    // Local iconic variables
    HObject  ho_ROI_Mirror, ho_ROI_0, ho_TrainingImages;
    HObject  ho_ModelImage, ho_ROI, ho_ComponentRegions;
    HObject  ho_ImageReduced, ho_R, ho_G, ho_B, ho_H, ho_S, ho_V;
    HObject  ho_Gray, ho_GrayMedian, ho_ImageROI, ho_BrightRegion;
    HObject  ho_BrightConnected, ho_CoreCandidates, ho_LEDCore, ho_RegionR, ho_RegionG;
    HObject  ho_RegionB, ho_RegionRG, ho_RegionRGBOrg, ho_RegionRGB;
    HObject  ho_ConnectedRegions, ho_SelectedRegionsNoHole, ho_ConnectedMayBeLED;
    HObject  ho_SelectedRegionsLED, ho_RegionLED, ho_Arrow, ho_DestCross;
    HObject  ho_LensRegion, ho_LensClosed, ho_LensFilled, ho_LensConnected, ho_LensCandidates, ho_LensSelected;
    HObject  ho_LEDGuard, ho_LeakBrightRegion, ho_LeakOpened;
    HObject  ho_RegionDifference, ho_LeakCandidates, ho_ObjectSelected, ho_Image;


    // Local control variables
    HTuple  hv_CirclesR, hv_CirclesC, hv_CirclesRadius;
    HTuple  hv_Circluarity, hv_CircleArea;
    HTuple  hv_CircleThreshold, hv_OpenCircleVal, hv_CheckPercent;
    HTuple  hv_DistanceThreshold, hv_LeakAreaThreshold, hv_isOK;
    HTuple  hv_LeakArea, hv_ErrorInfo, hv_BiasDis, hv_isOpened;
    HTuple  hv_ImageFiles, hv_Index, hv_Width, hv_Height, hv_WindowHandle = checkLeakPara.winHandle;
    HTuple  hv_Length, hv_IdxROI, hv_CenterY, hv_CenterX, hv_GuessRadius;
    HTuple  hv_AreaLED, hv_RowLED, hv_ColumnLED, hv_Distance;
    HTuple  hv_WhichisLED, hv_Number, hv_I, hv_Dis, hv_LEDX;
    HTuple  hv_LEDY, hv_NoCenterNumber, hv_Area, hv_Row, hv_Column;
    HTuple  hv_MinGray, hv_MaxGray, hv_RangeGray, hv_ThresholdLow, hv_CoreNumber;
    HTuple  hv_LeakGuardRadius, hv_LeakThreshold;
    HTuple  hv_FitRadius;
    HTuple  hv_EllipsePhi, hv_EllipseRadius1, hv_EllipseRadius2;
    HTuple  hv_LensThreshold, hv_LensNumber, hv_LensArea, hv_LensRow, hv_LensColumn;
    HTuple  hv_LensIdx, hv_LensDistance, hv_LensDistanceMin, hv_LensRadius;
    HTuple  hv_Channels;
    HTuple  hv_Exception;

    try {
        HALKit::MatToHObj(wMat.Image, ho_Image);
    } catch (std::exception &e) {
        return e.what();
    }


    hv_Circluarity = 0.15;
    hv_CircleArea = 32;
    hv_CircleThreshold = 220;
    hv_OpenCircleVal = 2.5;

    //从圆心算起，在直径的0.8里的才包含进去
    hv_CircleThreshold = 200;
    hv_CircleThreshold = checkLeakPara.CircleThreshold;
    hv_DistanceThreshold = checkLeakPara.DistanceThreshold;
    hv_LeakAreaThreshold = checkLeakPara.LeakAreaThreshold;
    hv_CheckPercent = checkLeakPara.CheckPercent;
    hv_isOK = 1;
    hv_LeakArea = 0.0;
    hv_ErrorInfo = "";
    hv_BiasDis = 0;

    try{
        DispObj(ho_Image,hv_WindowHandle);
    }
    catch(HalconCpp::HException & e){
        (void)e;
    }

    // ========== 遍历每个YOLO检测到的目标框 ==========
    constexpr int MIN_LENS_BOX_SIZE = 100;

    for(auto & info: wMat.Infos){
        info.LED_Bias = 0.0;
        info.LED_LeakArea = 0.0;
        info.LED_InnerRingFound = false;
        info.LED_CoreFound = false;
        info.LED_InnerRingCenter = cv::Point2d(-1.0, -1.0);
        info.LED_CoreCenter = cv::Point2d(-1.0, -1.0);
        info.LED_InnerRingRadius = 0.0;
        info.LED_CoreRadius = 0.0;
        info.LED_LeakContours.clear();
        bool isToLabel = false;  // 标记是否已经标注过错误（避免重复标注）
        
        // 计算检测框的边界坐标
        double c1 = info.rect.x;                      // 左上角X坐标
        double r1 = info.rect.y;                      // 左上角Y坐标
        double c2 = info.rect.x + info.rect.width;    // 右下角X坐标
        double r2 = info.rect.y + info.rect.height;   // 右下角Y坐标
        if(info.rect.width < MIN_LENS_BOX_SIZE || info.rect.height < MIN_LENS_BOX_SIZE){
            info.Classes = "NoLens";
            info.ColorStr = "red";
            wMat.ColorStr = "red";
            wMat.Result = (int)WrapMat::RESULT::NG;
            continue;
        }
        // 计算检测圆的半径（基于检测框尺寸的70%）
        // GuessRadius = CheckPercent × ((高度 + 宽度) / 4)
        hv_GuessRadius = hv_CheckPercent*(((r2-r1) + (c2-c1))*0.25);
        
        // 计算透镜中心坐标（检测框的几何中心）
        hv_CenterX = 0.5*(c1+c2);
        hv_CenterY = 0.5*(r1+r2);
        double fittedCenterX = hv_CenterX[0].D();
        double fittedCenterY = hv_CenterY[0].D();
        double fittedRadius = hv_GuessRadius[0].D();
        cv::RotatedRect fittedEllipse;
        hv_FitRadius = 0.0;
        hv_EllipseRadius1 = 0.0;
        hv_EllipseRadius2 = 0.0;
        hv_EllipsePhi = 0.0;
        if(FitLensEllipse(wMat.Image, info.rect, fittedCenterX, fittedCenterY, fittedRadius, fittedEllipse)){
            hv_CenterX = fittedCenterX;
            hv_CenterY = fittedCenterY;
            hv_FitRadius = fittedRadius;
            hv_EllipseRadius1 = ((std::max)(fittedEllipse.size.width, fittedEllipse.size.height)) * 0.5;
            hv_EllipseRadius2 = ((std::min)(fittedEllipse.size.width, fittedEllipse.size.height)) * 0.5;
            hv_EllipsePhi = fittedEllipse.angle * CV_PI / 180.0;
        }

        // 优先以灯芯外围的物理内圈作为偏芯和漏光基准。找不到可靠内圈时，
        // 保留下面的旧透镜算法作为兼容回退，避免影响既有产品参数。
        LedCoreInspection::Parameters coreParameters;
        coreParameters.brightnessFloor = (std::clamp)(checkLeakPara.CircleThreshold, 0.0, 255.0);
        coreParameters.referenceCenter = cv::Point2d(fittedCenterX, fittedCenterY);
        LedCoreInspection::Result coreMeasurement;
        if(LedCoreInspection::Inspect(wMat.Image, info.rect, coreMeasurement, coreParameters)){
            info.LED_InnerRingFound = coreMeasurement.ringFound;
            info.LED_CoreFound = coreMeasurement.coreFound;
            info.LED_InnerRingCenter = coreMeasurement.ringCenter;
            info.LED_CoreCenter = coreMeasurement.coreCenter;
            info.LED_InnerRingRadius = coreMeasurement.ringRadius;
            info.LED_CoreRadius = coreMeasurement.coreRadius;

            if(!coreMeasurement.coreFound){
                info.Classes = tr("No LED").toStdString();
                info.ColorStr = "red";
                wMat.ColorStr = "red";
                wMat.Result |= (int)WrapMat::RESULT::NG;
                DisplayLedCoreMeasurement(coreMeasurement, hv_WindowHandle, true);
                continue;
            }

            if(checkLeakPara.EnableBiasCheck){
                info.LED_Bias = coreMeasurement.biasDistance;
            }
            if(checkLeakPara.EnableLeakCheck){
                info.LED_LeakArea = coreMeasurement.leakArea;
                info.LED_LeakContours = coreMeasurement.leakContours;
            }

            const bool biasNG = checkLeakPara.EnableBiasCheck
                                && coreMeasurement.biasDistance > checkLeakPara.DistanceThreshold;
            const bool leakNG = checkLeakPara.EnableLeakCheck
                                && coreMeasurement.leakArea > 0.0
                                && coreMeasurement.leakArea >= checkLeakPara.LeakAreaThreshold;
            const bool measurementNG = biasNG || leakNG;

            if(measurementNG){
                QStringList defects;
                if(biasNG){
                    defects << (tr("LED Bias ") + QString::number(coreMeasurement.biasDistance, 'f', 2));
                }
                if(leakNG){
                    defects << (tr("Leak ") + QString::number(coreMeasurement.leakArea, 'f', 0));
                }
                info.Classes = defects.join("; ").toStdString();
                info.ColorStr = "red";
                wMat.ColorStr = "red";
                wMat.Result |= (int)WrapMat::RESULT::NG;
            }

            DisplayLedCoreMeasurement(coreMeasurement, hv_WindowHandle, measurementNG);
            continue;
        }

        // 异常处理：捕获Halcon算法可能抛出的异常
        try{
            // ========== 步骤1: 生成圆形ROI并提取图像 ==========
            // 在透镜中心生成圆形感兴趣区域
            GenCircle(&ho_ROI_Mirror, hv_CenterY, hv_CenterX, hv_GuessRadius);
            
            // 显示圆形ROI（青色边框）
            SetDraw(hv_WindowHandle, "margin");
            SetColor(hv_WindowHandle, "cyan");
            DispObj(ho_ROI_Mirror, hv_WindowHandle);
            if (0 != (int(hv_EllipseRadius1>0)))
            {
                HObject ho_FitEllipse;
                GenEllipse(&ho_FitEllipse, hv_CenterY, hv_CenterX, hv_EllipsePhi,
                           hv_EllipseRadius1, hv_EllipseRadius2);
                SetColor(hv_WindowHandle, "orange");
                DispObj(ho_FitEllipse, hv_WindowHandle);
                SetColor(hv_WindowHandle, "cyan");
            }
            
            // 提取ROI区域的图像
            SetDraw(hv_WindowHandle, "fill");
            ReduceDomain(ho_Image, ho_ROI_Mirror, &ho_ImageReduced);
            
            // ========== 步骤2: RGB三通道分离与阈值分割 ==========
            // 将图像分解为R、G、B三个通道
            CountChannels(ho_ImageReduced, &hv_Channels);
            if (0 != (int(hv_Channels==3)))
            {
                Decompose3(ho_ImageReduced, &ho_R, &ho_G, &ho_B);
                TransFromRgb(ho_R, ho_G, ho_B, &ho_H, &ho_S, &ho_V, "hsv");
            }
            else
            {
                CopyImage(ho_ImageReduced, &ho_V);
            }
            MedianImage(ho_V, &ho_GrayMedian, "circle", 3, "mirrored");
            ReduceDomain(ho_GrayMedian, ho_ROI_Mirror, &ho_ImageROI);
            MinMaxGray(ho_ROI_Mirror, ho_GrayMedian, 0, &hv_MinGray, &hv_MaxGray, &hv_RangeGray);

            hv_LensThreshold = hv_MinGray + (hv_MaxGray-hv_MinGray)*0.18;
            Threshold(ho_ImageROI, &ho_LensRegion, hv_LensThreshold, 255);
            ClosingCircle(ho_LensRegion, &ho_LensClosed, 6.0);
            FillUp(ho_LensClosed, &ho_LensFilled);
            Connection(ho_LensFilled, &ho_LensConnected);
            SelectShape(ho_LensConnected, &ho_LensCandidates, "area", "and",
                        hv_GuessRadius*hv_GuessRadius*1.2,
                        hv_GuessRadius*hv_GuessRadius*4.5);
            SelectShape(ho_LensCandidates, &ho_LensCandidates, "circularity", "and", 0.35, 1.0);
            CountObj(ho_LensCandidates, &hv_LensNumber);
            if (false && (0 != (int(hv_LensNumber>0))))
            {
                AreaCenter(ho_LensCandidates, &hv_LensArea, &hv_LensRow, &hv_LensColumn);
                hv_LensDistanceMin = -1;
                hv_LensIdx = 0;
                {
                    HTuple end_val_lens = hv_LensNumber-1;
                    HTuple step_val_lens = 1;
                    for (HTuple hv_J=0; hv_J.Continue(end_val_lens, step_val_lens); hv_J += step_val_lens)
                    {
                        DistancePp(HTuple(hv_LensRow[hv_J]), HTuple(hv_LensColumn[hv_J]),
                                   hv_CenterY, hv_CenterX, &hv_LensDistance);
                        if (0 != (int(hv_LensDistanceMin<0)))
                        {
                            hv_LensDistanceMin = hv_LensDistance;
                            hv_LensIdx = hv_J;
                        }
                        else if (0 != (int(hv_LensDistanceMin>hv_LensDistance)))
                        {
                            hv_LensDistanceMin = hv_LensDistance;
                            hv_LensIdx = hv_J;
                        }
                    }
                }
                SelectObj(ho_LensCandidates, &ho_LensSelected, hv_LensIdx+1);
                SmallestCircle(ho_LensSelected, &hv_CenterY, &hv_CenterX, &hv_LensRadius);
                GenCircle(&ho_ROI_Mirror, hv_CenterY, hv_CenterX, hv_GuessRadius);
                ReduceDomain(ho_GrayMedian, ho_ROI_Mirror, &ho_ImageROI);
                SetDraw(hv_WindowHandle, "margin");
                SetColor(hv_WindowHandle, "orange");
                DispObj(ho_LensSelected, hv_WindowHandle);
                SetDraw(hv_WindowHandle, "fill");
            }
            
            // 对每个通道进行阈值分割（提取亮度 >= CircleThreshold 的区域）
            Threshold(ho_ImageROI, &ho_RegionRGBOrg, hv_CircleThreshold, 255);

            // ========== 步骤3: 求交集找出白色亮区域 ==========
            // RGB三通道都亮的区域才是真正的白色亮区（LED或漏光）
            // Use brightness instead of RGB intersection so warm LEDs are not filtered out by a low B channel.
            
            // 形态学开运算去除小噪点（圆形结构元素，半径2.5）
            OpeningCircle(ho_RegionRGBOrg, &ho_RegionRGB, hv_OpenCircleVal);
            
            // 连通域分析：将独立的亮区分离成多个区域
            Connection(ho_RegionRGB, &ho_ConnectedRegions);

            // ========== 步骤4: 筛选LED候选区域 ==========
            // 筛选条件1: 孔洞面积在0-15之间（排除有大孔洞的区域）
            SelectShape(ho_ConnectedRegions, &ho_SelectedRegionsNoHole, "area_holes",
                        "and", 0, 15);
            
            // 筛选条件2: 圆形度 >= 0.15（LED应该是圆形的）
            SelectShape(ho_SelectedRegionsNoHole, &ho_ConnectedMayBeLED, "circularity",
                        "and", hv_Circluarity, 1.0);
            
            // 筛选条件3: 面积在32-2000之间（排除过小或过大的区域）
            SelectShape(ho_ConnectedMayBeLED, &ho_SelectedRegionsLED, "area", "and",
                        hv_CircleArea, 2000);

            // ========== 步骤5: 检查是否找到LED ==========
            MinMaxGray(ho_ROI_Mirror, ho_GrayMedian, 0, &hv_MinGray, &hv_MaxGray, &hv_RangeGray);
            hv_ThresholdLow = hv_MaxGray-10;
            if (0 != (int(hv_ThresholdLow<0)))
            {
                hv_ThresholdLow = 0;
            }
            Threshold(ho_ImageROI, &ho_BrightRegion, hv_ThresholdLow, 255);
            Connection(ho_BrightRegion, &ho_BrightConnected);
            SelectShape(ho_BrightConnected, &ho_CoreCandidates, "area", "and", 5, 800);
            CountObj(ho_CoreCandidates, &hv_CoreNumber);
            if (0 != (int(hv_CoreNumber<1)))
            {
                hv_ThresholdLow = hv_MaxGray-20;
                if (0 != (int(hv_ThresholdLow<0)))
                {
                    hv_ThresholdLow = 0;
                }
                Threshold(ho_ImageROI, &ho_BrightRegion, hv_ThresholdLow, 255);
                Connection(ho_BrightRegion, &ho_BrightConnected);
                SelectShape(ho_BrightConnected, &ho_CoreCandidates, "area", "and", 5, 1500);
                CountObj(ho_CoreCandidates, &hv_CoreNumber);
            }
            if (0 != (int(hv_CoreNumber<1)))
            {
                hv_ThresholdLow = hv_MaxGray-35;
                if (0 != (int(hv_ThresholdLow<0)))
                {
                    hv_ThresholdLow = 0;
                }
                Threshold(ho_ImageROI, &ho_BrightRegion, hv_ThresholdLow, 255);
                Connection(ho_BrightRegion, &ho_BrightConnected);
                SelectShape(ho_BrightConnected, &ho_CoreCandidates, "area", "and", 5, 3000);
            }

            HalconCpp::HTuple hv_Number = 0;
            CountObj(ho_CoreCandidates, &hv_Number);
            
            // 如果没有找到符合条件的LED区域 → NG
            if (0 != (int(hv_Number<1)))
            {
                auto Str = tr("No LED");
                info.Classes = Str.toStdString();
                info.ColorStr = "red";
                wMat.ColorStr = "red";
                wMat.Result |= (int)WrapMat::RESULT::NG;
                continue;  // 跳过后续检测，处理下一个目标框
            }

            // 显示所有候选LED区域（青色）
            SetColor(hv_WindowHandle, "cyan");
            DispObj(ho_SelectedRegionsLED, hv_WindowHandle);
            
            // ========== 步骤6: 定位真正的LED（选择最靠近透镜中心的区域） ==========
            // 计算所有候选LED的质心坐标
            AreaCenter(ho_CoreCandidates, &hv_AreaLED, &hv_RowLED, &hv_ColumnLED);
            
            // 初始化变量
            hv_Distance = -1;      // 最小距离（初始值-1表示未初始化）
            hv_WhichisLED = 0;     // 最靠近中心的LED索引
            hv_LEDX = 0;           // LED中心X坐标
            hv_LEDY = 0;           // LED中心Y坐标
            
            CountObj(ho_CoreCandidates, &hv_Number);
            
            // 遍历所有候选LED，找出距离透镜中心最近的那个
            {
                HTuple end_val121 = hv_Number-1;
                HTuple step_val121 = 1;
                for (hv_I=0; hv_I.Continue(end_val121, step_val121); hv_I += step_val121)
                {
                    // 计算当前LED质心到透镜中心的距离
                    DistancePp(HTuple(hv_RowLED[hv_I]), HTuple(hv_ColumnLED[hv_I]), hv_CenterY,
                               hv_CenterX, &hv_Dis);
                    
                    // 第一次或找到更近的LED时更新
                    if (0 != (int(hv_Distance<0)))  // 第一次
                    {
                        hv_Distance = hv_Dis;
                        hv_WhichisLED = hv_I;
                    }
                    else if (0 != (int(hv_Distance>hv_Dis)))  // 找到更近的
                    {
                        hv_Distance = hv_Dis;
                        hv_WhichisLED = hv_I;
                    }
                }
            }

            // 提取选中的LED区域
            hv_LEDX = HTuple(hv_ColumnLED[hv_WhichisLED]);
            hv_LEDY = HTuple(hv_RowLED[hv_WhichisLED]);
            SelectObj(ho_CoreCandidates, &ho_LEDCore, 1+hv_WhichisLED);
            
            // 重新计算LED的精确质心（用于后续偏心检测）
#if 0
            SetColor(hv_WindowHandle, "forest green");
#else
            AreaCenter(ho_LEDCore, &hv_AreaLED, &hv_LEDY, &hv_LEDX);
#endif

            CountObj(ho_SelectedRegionsLED, &hv_Number);
            if (0 != (int(hv_Number>0)))
            {
                AreaCenter(ho_SelectedRegionsLED, &hv_AreaLED, &hv_RowLED, &hv_ColumnLED);
                hv_Distance = -1;
                hv_WhichisLED = 0;
                {
                    HTuple end_val122 = hv_Number-1;
                    HTuple step_val122 = 1;
                    for (hv_I=0; hv_I.Continue(end_val122, step_val122); hv_I += step_val122)
                    {
                        DistancePp(HTuple(hv_RowLED[hv_I]), HTuple(hv_ColumnLED[hv_I]), hv_LEDY,
                                   hv_LEDX, &hv_Dis);
                        if (0 != (int(hv_Distance<0)))
                        {
                            hv_Distance = hv_Dis;
                            hv_WhichisLED = hv_I;
                        }
                        else if (0 != (int(hv_Distance>hv_Dis)))
                        {
                            hv_Distance = hv_Dis;
                            hv_WhichisLED = hv_I;
                        }
                    }
                }
                SelectObj(ho_SelectedRegionsLED, &ho_RegionLED, 1+hv_WhichisLED);
            }
            else
            {
                SelectObj(ho_LEDCore, &ho_RegionLED, 1);
            }
            hv_LeakGuardRadius = hv_GuessRadius*LEAK_LED_GUARD_DILATION_RATIO;
            DilationCircle(ho_LEDCore, &ho_LEDGuard, hv_LeakGuardRadius);
            SetColor(hv_WindowHandle, "forest green");
            DispObj(ho_LEDGuard, hv_WindowHandle);
            // ========== 步骤7: LED偏心检测 ==========
            // 计算LED中心与透镜中心的距离（偏心距离）
            DistancePp(hv_LEDY, hv_LEDX, hv_CenterY, hv_CenterX, &hv_BiasDis);
            if(checkLeakPara.EnableBiasCheck){
                info.LED_Bias = hv_BiasDis[0].D();
            }

            // 判断偏心距离是否超过阈值（默认12像素）
            if (checkLeakPara.EnableBiasCheck && (0 != (int(hv_BiasDis>hv_DistanceThreshold))))
            {
                // 偏心超标 → NG
                hv_isOK = 0;
                SetColor(hv_WindowHandle, "red");
                hv_ErrorInfo = "偏心";  // 错误信息：偏心
                
                // 标注错误信息（只标注一次）
                if(false == isToLabel)
                {
                    auto Str = tr("LED Bias ") + QString::number(hv_BiasDis[0].D());
                    info.Classes = Str.toStdString();
                    info.ColorStr = "red";
                    wMat.Result |= (int)WrapMat::RESULT::NG;
                    isToLabel = true;
                }
            }
            else
            {
                // 偏心正常 → 绿色显示
                SetColor(hv_WindowHandle, "green");
            }
            
            // 可视化：绘制LED中心到透镜中心的箭头（显示偏心方向和距离）
            gen_arrow_contour_xld(&ho_Arrow, hv_LEDY, hv_LEDX, hv_CenterY, hv_CenterX,
                                  5, 5);
            DispObj(ho_Arrow, hv_WindowHandle);
            
            // 可视化：在透镜中心绘制黄色十字标记
            SetColor(hv_WindowHandle, "yellow");
            GenCrossContourXld(&ho_DestCross, hv_CenterY, hv_CenterX, 24, 0.785398);
            DispObj(ho_DestCross, hv_WindowHandle);

            // ========== 步骤8: 漏光检测 ==========
            // 原理：亮区域 - LED区域 = 漏光区域
            // 如果漏光区域面积超过阈值，则判定为漏光NG
            
            if(checkLeakPara.EnableLeakCheck)
            {
            hv_NoCenterNumber = 0;
            
            // 计算差集：所有亮区域 - LED区域 = 可能的漏光区域
            hv_LeakThreshold = hv_MaxGray-45;
            if (0 != (int(hv_LeakThreshold<hv_CircleThreshold)))
            {
                hv_LeakThreshold = hv_CircleThreshold;
            }
            if (0 != (int(hv_LeakThreshold>255)))
            {
                hv_LeakThreshold = 255;
            }
            Threshold(ho_ImageROI, &ho_LeakBrightRegion, hv_LeakThreshold, 255);
            OpeningCircle(ho_LeakBrightRegion, &ho_LeakOpened, hv_OpenCircleVal);

            hv_LeakGuardRadius = hv_GuessRadius*LEAK_LED_GUARD_DILATION_RATIO;
            DilationCircle(ho_LEDCore, &ho_LEDGuard, hv_LeakGuardRadius);
            SetDraw(hv_WindowHandle, "margin");
            SetColor(hv_WindowHandle, "purple");
            DispObj(ho_LEDGuard, hv_WindowHandle);
            SetDraw(hv_WindowHandle, "fill");
            Difference(ho_LeakOpened, ho_LEDGuard, &ho_RegionDifference);
            Connection(ho_RegionDifference, &ho_LeakCandidates);
            
            // 统计漏光候选区域的数量
            CountObj(ho_LeakCandidates, &hv_NoCenterNumber);
            
            // 注意：Halcon的区域索引从1开始（不是0）
            hv_LeakArea = 0.0;
            
            // 遍历所有漏光候选区域
            {
                HTuple end_val170 = hv_NoCenterNumber;
                HTuple step_val170 = 1;
                for (hv_I=1; hv_I.Continue(end_val170, step_val170); hv_I += step_val170)
                {
                    // 选择第i个漏光候选区域
                    SelectObj(ho_LeakCandidates, &ho_ObjectSelected, hv_I);
                    
                    // 计算该区域的面积和质心
                    AreaCenter(ho_ObjectSelected, &hv_Area, &hv_Row, &hv_Column);
                    
                    // 注释掉的代码：原本想限制只检测靠近LED的漏光，但实际未启用
                    //DistancePp(hv_LEDY, hv_LEDX, hv_Row, hv_Column, &hv_Dis);
                    //if (0 != (int(hv_Dis<hv_GuessRadius)))
                    
                    {
                        // 判断漏光面积是否超过阈值（默认300像素²）
                        if (0 != (int(hv_Area>hv_LeakArea)))
                        {
                            hv_LeakArea = hv_Area;
                        }
                        if (0 != (int(hv_Area<hv_LeakAreaThreshold)))
                        {
                            // 面积小于阈值 → 正常，绿色显示
                            SetColor(hv_WindowHandle, "orange");
                        }
                        else
                        {
                            // 面积超过阈值 → 漏光NG
                            hv_isOK = 0;
                            SetColor(hv_WindowHandle, "red");
                            hv_ErrorInfo = "漏光";  // 错误信息：漏光
                            hv_LeakArea = hv_Area;
                            
                            // 标注错误信息（只标注一次）
                            if(false == isToLabel)
                            {
                                auto Str = tr("Leak ") + QString::number(hv_Area[0].D());
                                info.Classes = Str.toStdString();
                                info.ColorStr = "red";
                                wMat.Result |= (int)WrapMat::RESULT::NG;
                                isToLabel = true;
                            }
                        }
                        
                        // 显示该漏光区域（绿色或红色）
                        DispObj(ho_ObjectSelected, hv_WindowHandle);
                    }
                }
            }
            info.LED_LeakArea = hv_LeakArea[0].D();
            }
        }
        // ========== 异常处理 ==========
        catch(HalconCpp::HException & Excption)
        {
            // 捕获Halcon算法异常（如图像格式错误、参数越界等）
            HTuple Error;
            Excption.ToHTuple(&Error);
            ErrorInfo = Error.ToString().Text();
            std::cout << ErrorInfo << std::endl;
            
            // 记录错误日志
            auto Str = tr("LeakError");
            FormHistory::Ins()->addInfo(tr("check leak process error"));
            
            // 标记为NG
            info.Classes = Str.toStdString();
            info.ColorStr = "red";
            wMat.Result |= (int)WrapMat::RESULT::NG;
        }
    }
    return ErrorInfo;


#if 0

    //参数设置
    hv_Circluarity = 0.25;
    hv_CircleArea = 105;
    hv_CircleThreshold = 220;
    hv_OpenCircleVal = 2.5;
    //从圆心算起，在直径的0.8里的才包含进去
    hv_CheckPercent = 0.65;

    //重新赋值
    hv_CircleThreshold = checkLeakPara.CircleThreshold;
    hv_DistanceThreshold = checkLeakPara.DistanceThreshold;

    hv_LeakAreaThreshold = checkLeakPara.LeakAreaThreshold;
    hv_CheckPercent = checkLeakPara.CheckPercent;
    hv_isOK = 1;
    hv_LeakArea = 0.0;
    hv_ErrorInfo = "";
    hv_BiasDis = 0;
    SetDraw(hv_WindowHandle,"fill");
    //准备参数

    //hv_Length = (int)checkLeakPara.ROI.size();
    hv_Length = (int)OutPut.size();

    for(auto & info: wMat.infos)
    {
        info.rect;
    }
    //edit



    {
        bool isToLabel = false;
        for(size_t IdxROI = 0; IdxROI < OutPut.size(); IdxROI++)
        {
            try
            {
                double c1 = OutPut[IdxROI].box.x;
                double r1 = OutPut[IdxROI].box.y;
                double c2 = OutPut[IdxROI].box.x + OutPut[IdxROI].box.width;
                double r2 = OutPut[IdxROI].box.y + OutPut[IdxROI].box.height;

                hv_GuessRadius = hv_CheckPercent*(((r2-r1) + (c2-c1))*0.25);
                hv_CenterX = 0.5*(c1+c2);
                hv_CenterY = 0.5*(r1+r2);

                //GenRectangle1(&ho_ROI_Mirror, r1,c1,r2,c2);
                GenCircle(&ho_ROI_Mirror,hv_CenterY, hv_CenterX, hv_GuessRadius);

                ReduceDomain(ho_Image, ho_ROI_Mirror, &ho_ImageReduced);
                Decompose3(ho_ImageReduced, &ho_R, &ho_G, &ho_B);
                Threshold(ho_R, &ho_RegionR, hv_CircleThreshold, 255);
                Threshold(ho_G, &ho_RegionG, hv_CircleThreshold, 255);
                Threshold(ho_B, &ho_RegionB, hv_CircleThreshold, 255);

                Intersection(ho_RegionR, ho_RegionG, &ho_RegionRG);
                Intersection(ho_RegionRG, ho_RegionB, &ho_RegionRGBOrg);
                OpeningCircle(ho_RegionRGBOrg, &ho_RegionRGB, hv_OpenCircleVal);
                Connection(ho_RegionRGB, &ho_ConnectedRegions);


                SelectShape(ho_ConnectedRegions, &ho_SelectedRegionsNoHole, "area_holes",
                            "and", 0, 15);
                //选出最圆形的，面积大于某个数的作为灯珠
                SelectShape(ho_SelectedRegionsNoHole, &ho_ConnectedMayBeLED, "circularity",
                            "and", hv_Circluarity, 1.0);
                SelectShape(ho_ConnectedMayBeLED, &ho_SelectedRegionsLED, "area", "and",
                            hv_CircleArea, 1000);
                AreaCenter(ho_SelectedRegionsLED, &hv_AreaLED, &hv_RowLED, &hv_ColumnLED);
                //即便这样，也有一点点可能不是led，从这个找到最离中间点最近的作为led
                //因为yolo必须检测到led，才能执行这个步骤，所以肯定存在LED


                hv_Distance = -1;
                hv_WhichisLED = 0;
                CountObj(ho_SelectedRegionsLED, &hv_Number);
                {
                    HTuple end_val121 = hv_Number-1;
                    HTuple step_val121 = 1;
                    for (hv_I=0; hv_I.Continue(end_val121, step_val121); hv_I += step_val121)
                    {
                        DistancePp(HTuple(hv_RowLED[hv_I]), HTuple(hv_ColumnLED[hv_I]), hv_CenterY,
                                   hv_CenterX, &hv_Dis);
                        if (0 != (int(hv_Distance<0)))
                        {
                            hv_Distance = hv_Dis;
                            hv_WhichisLED = hv_I;
                        }
                        else
                        {
                            if (0 != (int(hv_Distance>hv_Dis)))
                            {
                                hv_Distance = hv_Dis;
                                hv_WhichisLED = hv_I;
                            }
                        }
                    }
                }


                //
                //DispObj(ho_SelectedRegionsLED, hv_WindowHandle);

                hv_LEDX = HTuple(hv_ColumnLED[hv_WhichisLED]);
                hv_LEDY = HTuple(hv_RowLED[hv_WhichisLED]);
                SelectObj(ho_SelectedRegionsLED, &ho_RegionLED, 1+hv_WhichisLED);

                SetColor(hv_WindowHandle,"forest green");
                //gen_cross_contour_xld (Cross, LEDY, LEDX, 24, 0.785398)
                //Test
                DispObj(ho_RegionLED, hv_WindowHandle);
                //检测LED和透镜偏心距离，大于某个阈值就NG
                DistancePp(hv_LEDY, hv_LEDX, hv_CenterY, hv_CenterX, &hv_BiasDis);


                if (0 != (int(hv_BiasDis>hv_DistanceThreshold)))
                {
                    hv_isOK = 0;
                    SetColor(hv_WindowHandle,"red");
                    hv_ErrorInfo = //'偏心'
                        "\345\201\217\345\277\203";
                    if(false == isToLabel)
                    {
                        OutPut[IdxROI].className = StrLEDBias;// + std::to_string(int(hv_BiasDis[0].D()));
                        OutPut[IdxROI].value[MAX_VALUE-1] = ERRORCLASS_LEAK;
                        OutPut[IdxROI].value[IDX_OF_BIAS] = hv_BiasDis[0].D();
                        OutPut[IdxROI].value[IDX_OF_LEAK] = 0.0;;
                        isToLabel = true;
                    }
                }
                else
                {

                    SetColor(hv_WindowHandle,"green");
                }

                checkLeakPara.BiasDis = hv_BiasDis[0].D();

                gen_arrow_contour_xld(&ho_Arrow, hv_LEDY, hv_LEDX, hv_CenterY, hv_CenterX,
                                      5, 5);

                DispObj(ho_Arrow, hv_WindowHandle);

                SetColor(hv_WindowHandle,"yellow");
                GenCrossContourXld(&ho_DestCross, hv_CenterY, hv_CenterX, 24, 0.785398);

                DispObj(ho_DestCross, hv_WindowHandle);

                //检测到漏光的光斑面积大于多少就NG
                //在指定半径内的才算透光，因为有可能检测到透镜边缘的光斑，那个不是leak
                hv_NoCenterNumber = 0;
                Difference(ho_SelectedRegionsNoHole, ho_RegionLED, &ho_RegionDifference);
                CountObj(ho_RegionDifference, &hv_NoCenterNumber);
                //sb halcon 算数组的角标从0开始，但是算区域的角标从1开始

                hv_LeakArea = 0.0;
                {
                    HTuple end_val170 = hv_NoCenterNumber;
                    HTuple step_val170 = 1;
                    for (hv_I=1; hv_I.Continue(end_val170, step_val170); hv_I += step_val170)
                    {
                        SelectObj(ho_RegionDifference, &ho_ObjectSelected, hv_I);
                        AreaCenter(ho_ObjectSelected, &hv_Area, &hv_Row, &hv_Column);
                        //DistancePp(hv_LEDY, hv_LEDX, hv_Row, hv_Column, &hv_Dis);
                        //离LED的半径小于0.8倍的透镜半径距离被统计
                        //if (0 != (int(hv_Dis<hv_GuessRadius)))
                        {
                            if (0 != (int(hv_Area<hv_LeakAreaThreshold)))
                            {

                                SetColor(hv_WindowHandle,"green");
                            }
                            else
                            {
                                hv_isOK = 0;

                                SetColor(hv_WindowHandle,"red");
                                hv_ErrorInfo = //'漏光'
                                    "\346\274\217\345\205\211";
                                hv_LeakArea = hv_Area;

                                if(false == isToLabel)
                                {
                                    OutPut[IdxROI].className = "漏光";
                                    OutPut[IdxROI].value[MAX_VALUE-1] = ERRORCLASS_LEAK;
                                    OutPut[IdxROI].value[IDX_OF_BIAS] = 0.0;
                                    OutPut[IdxROI].value[IDX_OF_LEAK] = hv_LeakArea[0].D();;
                                    isToLabel = true;
                                }

                            }
                            DispObj(ho_ObjectSelected, hv_WindowHandle);
                        }

                    }
                }
                checkLeakPara.LeakArea = hv_LeakArea[0].D();
                // stop(...); only in hdevelop
            }
            // catch (Exception)
            catch (HException &HDevExpDefaultException)
            {
                HDevExpDefaultException.ToHTuple(&hv_Exception);
                // qDebug() << hv_Exception.ToString().Text();
            }

            //endfor idx of roi
        }
    }

    SetDraw(hv_WindowHandle,"margin");

    if(0 == hv_isOK[0].I()){
        ErrorInfo = "HaveLeakArea";
    }

#endif
    return ErrorInfo;

}





#endif
