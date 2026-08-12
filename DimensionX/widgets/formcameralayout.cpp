#include <pch.h>
#include "formcameralayout.h"
#include "formcamerapannel.h"
#include "formcameradisplay.h"
#include "ui_formcameralayout.h"
#include "camera.h"
#include "hallabel.h"
#include "machine.h"
#include "cvalgrothim.h"
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <limits>

static cv::Scalar colorFromResult(const std::string &colorStr)
{
    if(colorStr == "green"){
        return cv::Scalar(0, 255, 0);
    }
    if(colorStr == "blue"){
        return cv::Scalar(255, 0, 0);
    }
    if(colorStr == "cyan"){
        return cv::Scalar(255, 255, 0);
    }
    return cv::Scalar(0, 0, 255);
}

static QString resultName(int result)
{
    if(HAS_MASK(result, WrapMat::RESULT::NG)){
        return "NG";
    }
    if(HAS_MASK(result, WrapMat::RESULT::RECHECK)){
        return "RECHECK";
    }
    if(HAS_MASK(result, WrapMat::RESULT::OK)){
        return "OK";
    }
    return "UNCHECK";
}

// 分析NG的具体原因并返回分类名称
static QString getNGReason(const WrapMat &wMat)
{
    // 1. 检查是否为 NotFound（YOLO未检测到目标）
    if(wMat.Infos.empty()){
        return "NotFound";
    }

    // 2. 检查检测结果中的类别名称
    for(const auto &info : wMat.Infos){
        QString classes = QString::fromStdString(info.Classes);

        // 亮度过高
        if(classes.contains("bright", Qt::CaseInsensitive)){
            return "Bright";
        }

        if(classes.contains("NoLens", Qt::CaseInsensitive) || classes.contains("No Lens", Qt::CaseInsensitive)){
            return "NoLens";
        }

        // 漏光检测：No LED
        if(classes.contains("No LED", Qt::CaseInsensitive)){
            return "NoLED";
        }

        // 漏光检测：LED偏心
        if(classes.contains("Bias", Qt::CaseInsensitive) || classes.contains("偏心", Qt::CaseInsensitive)){
            return "Bias";
        }

        // 漏光检测：漏光
        if(classes.contains("Leak", Qt::CaseInsensitive) || classes.contains("漏光", Qt::CaseInsensitive)){
            return "Leak";
        }

        // 根据NG类别名称细分
        if(classes.contains("Scratch", Qt::CaseInsensitive) || classes.contains("划伤", Qt::CaseInsensitive)){
            return "ClassNG_Scratch";
        }
        if(classes.contains("Leak", Qt::CaseInsensitive) || classes.contains("漏光", Qt::CaseInsensitive)){
            return "ClassNG_Leak";
        }
        if(classes.contains("LightOff", Qt::CaseInsensitive) || classes.contains("灯灭", Qt::CaseInsensitive)){
            return "ClassNG_LightOff";
        }
        if(classes.contains("Abnormal", Qt::CaseInsensitive) || classes.contains("异常", Qt::CaseInsensitive)){
            return "ClassNG_Abnormal";
        }
        if(classes.contains("Damaged", Qt::CaseInsensitive) || classes.contains("损坏", Qt::CaseInsensitive)){
            return "ClassNG_Damaged";
        }

        // 类别NG（YOLO检测到的类别属于NG类，但不在上述细分中）
        if(!WrapMat::contains(WrapMat::getClassesOK(), info.Classes) &&
           !WrapMat::contains(WrapMat::getClassesRecheck(), info.Classes)){
            return "ClassNG_Other";
        }
    }

    // 3. 其他NG原因
    return "Other";
}

static std::string fixedPrecision(double value)
{
    char msg[32];
    sprintf_s(msg, "%.2lf", value);
    return msg;
}

static int textY(int baseY, int minY)
{
    return baseY > minY ? baseY : minY;
}

static void drawOutlinedRect(cv::Mat &image, const cv::Rect &rect, const cv::Scalar &color, int thickness)
{
    cv::rectangle(image, rect, cv::Scalar(0, 0, 0), thickness + 3);
    cv::rectangle(image, rect, color, thickness);
}

static void drawOutlinedRect(cv::Mat &image, const cv::Point &pt1, const cv::Point &pt2,
                             const cv::Scalar &color, int thickness)
{
    cv::rectangle(image, pt1, pt2, cv::Scalar(0, 0, 0), thickness + 3);
    cv::rectangle(image, pt1, pt2, color, thickness);
}

static void drawOutlinedText(cv::Mat &image, const std::string &text, const cv::Point &org,
                             double fontScale, const cv::Scalar &color, int thickness)
{
    cv::putText(image, text, org, cv::FONT_HERSHEY_SIMPLEX, fontScale,
                cv::Scalar(0, 0, 0), thickness + 2);
    cv::putText(image, text, org, cv::FONT_HERSHEY_SIMPLEX, fontScale, color, thickness);
}

static void drawShiftedContours(cv::Mat &image, const std::vector<std::vector<cv::Point>> &contours,
                                const cv::Point &offset, const cv::Scalar &color, int thickness)
{
    std::vector<std::vector<cv::Point>> shifted = contours;
    for(auto &contour : shifted){
        for(auto &point : contour){
            point += offset;
        }
    }
    cv::drawContours(image, shifted, -1, cv::Scalar(0, 0, 0), thickness + 3);
    cv::drawContours(image, shifted, -1, color, thickness);
}

static void drawLedCoreMeasurement(cv::Mat &image, const WrapMat::Info &info,
                                   double biasUpper, double leakUpper)
{
    if(!info.LED_InnerRingFound){
        return;
    }

    const bool coreMissing = !info.LED_CoreFound;
    const bool biasNG = info.LED_CoreFound && info.LED_Bias > biasUpper;
    const bool leakNG = info.LED_LeakArea > 0.0 && info.LED_LeakArea >= leakUpper;
    const cv::Scalar stateColor = (coreMissing || biasNG || leakNG)
                                      ? cv::Scalar(0, 0, 255)
                                      : cv::Scalar(0, 220, 0);
    const cv::Point ringCenter(cvRound(info.LED_InnerRingCenter.x),
                               cvRound(info.LED_InnerRingCenter.y));

    cv::circle(image, ringCenter, cvRound(info.LED_InnerRingRadius),
               cv::Scalar(0, 0, 0), 6, cv::LINE_AA);
    cv::circle(image, ringCenter, cvRound(info.LED_InnerRingRadius),
               cv::Scalar(255, 255, 0), 2, cv::LINE_AA);
    cv::drawMarker(image, ringCenter, cv::Scalar(0, 0, 0), cv::MARKER_CROSS, 18, 6, cv::LINE_AA);
    cv::drawMarker(image, ringCenter, cv::Scalar(0, 255, 255), cv::MARKER_CROSS, 18, 2, cv::LINE_AA);

    if(info.LED_CoreFound){
        const cv::Point coreCenter(cvRound(info.LED_CoreCenter.x), cvRound(info.LED_CoreCenter.y));
        cv::circle(image, coreCenter, (std::max)(2, cvRound(info.LED_CoreRadius)),
                   cv::Scalar(0, 0, 0), 6, cv::LINE_AA);
        cv::circle(image, coreCenter, (std::max)(2, cvRound(info.LED_CoreRadius)),
                   cv::Scalar(255, 0, 255), 2, cv::LINE_AA);
        cv::drawMarker(image, coreCenter, cv::Scalar(0, 0, 0), cv::MARKER_CROSS, 14, 6, cv::LINE_AA);
        cv::drawMarker(image, coreCenter, stateColor, cv::MARKER_CROSS, 14, 2, cv::LINE_AA);
        cv::arrowedLine(image, coreCenter, ringCenter, cv::Scalar(0, 0, 0),
                        6, cv::LINE_AA, 0, 0.25);
        cv::arrowedLine(image, coreCenter, ringCenter, stateColor,
                        2, cv::LINE_AA, 0, 0.25);
    }

    if(!info.LED_LeakContours.empty()){
        drawShiftedContours(image, info.LED_LeakContours, cv::Point(),
                            leakNG ? cv::Scalar(0, 0, 255) : cv::Scalar(0, 165, 255), 2);
    }
}

static void drawBatchLeakOverlay(const cv::Mat &source, cv::Mat &marked,
                                 const WrapMat::Info &info, double leakUpper)
{
    cv::Rect imageRect(0, 0, source.cols, source.rows);
    cv::Rect roi = info.rect & imageRect;
    if(roi.width < 16 || roi.height < 16){
        return;
    }

    cv::Mat roiImage = source(roi);
    cv::Mat gray;
    if(roiImage.channels() == 1){
        gray = roiImage.clone();
    }
    else{
        cv::cvtColor(roiImage, gray, cv::COLOR_BGR2GRAY);
    }

    cv::medianBlur(gray, gray, 5);

    double minGray = 0.0;
    double maxGray = 0.0;
    cv::minMaxLoc(gray, &minGray, &maxGray);
    double range = maxGray - minGray;
    if(range < 12.0){
        return;
    }

    cv::Mat coreMask;
    double coreThreshold = maxGray - range * 0.28;
    cv::threshold(gray, coreMask, coreThreshold, 255, cv::THRESH_BINARY);
    cv::morphologyEx(coreMask, coreMask, cv::MORPH_OPEN,
                     cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(3, 3)));

    cv::Mat labels, stats, centroids;
    int count = cv::connectedComponentsWithStats(coreMask, labels, stats, centroids, 8);
    int bestLabel = -1;
    double bestScore = (std::numeric_limits<double>::max)();
    cv::Point2d roiCenter(roi.width * 0.5, roi.height * 0.5);
    for(int label = 1; label < count; ++label){
        int area = stats.at<int>(label, cv::CC_STAT_AREA);
        if(area < 8){
            continue;
        }
        cv::Point2d center(centroids.at<double>(label, 0), centroids.at<double>(label, 1));
        double distance = cv::norm(center - roiCenter);
        double score = distance - area * 0.02;
        if(score < bestScore){
            bestScore = score;
            bestLabel = label;
        }
    }

    cv::Mat selectedCore = cv::Mat::zeros(coreMask.size(), CV_8UC1);
    cv::Point2d coreCenter = roiCenter;
    double coreRadius = (std::min)(roi.width, roi.height) * 0.08;
    if(bestLabel > 0){
        selectedCore = labels == bestLabel;
        coreCenter = cv::Point2d(centroids.at<double>(bestLabel, 0), centroids.at<double>(bestLabel, 1));
        double coreArea = stats.at<int>(bestLabel, cv::CC_STAT_AREA);
        coreRadius = (std::max)(coreRadius, std::sqrt(coreArea / CV_PI) * 1.8);

        std::vector<std::vector<cv::Point>> coreContours;
        cv::findContours(selectedCore, coreContours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
        drawShiftedContours(marked, coreContours, roi.tl(), cv::Scalar(0, 180, 0), 2);
    }

    cv::Mat leakMask;
    double leakThreshold = maxGray - range * 0.45;
    cv::threshold(gray, leakMask, leakThreshold, 255, cv::THRESH_BINARY);
    cv::morphologyEx(leakMask, leakMask, cv::MORPH_OPEN,
                     cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(3, 3)));

    cv::Mat guardMask = cv::Mat::zeros(leakMask.size(), CV_8UC1);
    cv::circle(guardMask, coreCenter, (int)(coreRadius + 3.0), cv::Scalar(255), -1);
    leakMask.setTo(0, guardMask);

    std::vector<std::vector<cv::Point>> leakContours;
    cv::findContours(leakMask, leakContours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
    std::vector<std::vector<cv::Point>> filteredContours;
    double maxArea = roi.area() * 0.25;
    for(const auto &contour : leakContours){
        double area = cv::contourArea(contour);
        if(area >= 4.0 && area <= maxArea){
            filteredContours.push_back(contour);
        }
    }

    if(!filteredContours.empty()){
        cv::Scalar leakColor = info.LED_LeakArea > leakUpper ? cv::Scalar(0, 0, 255) : cv::Scalar(0, 165, 255);
        drawShiftedContours(marked, filteredContours, roi.tl(), leakColor, 2);
    }
}

static QString safeFileToken(QString text)
{
    if(text.isEmpty()){
        return "Unknown";
    }

    static const QString invalidChars = "<>:\"/\\|?*";
    for(int i = 0; i < text.size(); ++i){
        QChar ch = text.at(i);
        if(ch.isSpace() || invalidChars.contains(ch)){
            text[i] = '_';
        }
    }
    while(text.contains("__")){
        text.replace("__", "_");
    }
    return text.trimmed();
}

static bool classContains(const WrapMat::Info &info, const QString &text)
{
    return QString::fromStdString(info.Classes).contains(text, Qt::CaseInsensitive);
}

static bool isLeakInfo(const WrapMat::Info &info)
{
    return info.LED_LeakArea > 0.0 || classContains(info, "Leak");
}

static const char *halconInfoColor(const WrapMat::Info &info)
{
    return isLeakInfo(info) ? "yellow" : info.ColorStr.c_str();
}

static bool isBiasInfo(const WrapMat::Info &info)
{
    return info.LED_Bias > 0.0 || classContains(info, "Bias");
}

static QString rectToken(const WrapMat::Info &info)
{
    return QString("x%1_y%2_w%3_h%4")
        .arg(info.rect.x)
        .arg(info.rect.y)
        .arg(info.rect.width)
        .arg(info.rect.height);
}

static QString batchFileBaseName(const QFileInfo &fileInfo, const WrapMat &wMat)
{
    QStringList parts;
    parts << fileInfo.completeBaseName();
    parts << resultName(wMat.Result);

    if(HAS_MASK(wMat.Result, WrapMat::RESULT::NG)){
        QString reason = getNGReason(wMat);
        parts << reason;

        for(const auto &info : wMat.Infos){
            if(reason == "NoLens"){
                parts << rectToken(info);
                break;
            }
            if(reason == "Leak" && isLeakInfo(info)){
                parts << rectToken(info);
                parts << ("leak" + QString::number((int)info.LED_LeakArea));
                break;
            }
            if(reason == "Bias" && isBiasInfo(info)){
                parts << rectToken(info);
                parts << ("bias" + QString::number(info.LED_Bias, 'f', 1));
                break;
            }
        }
    }

    for(QString &part : parts){
        part = safeFileToken(part);
    }
    return parts.join("_") + ".jpg";
}

static void drawBatchResult(WrapMat &wMat)
{
    if(wMat.Image.empty()){
        return;
    }

    cv::Mat marked = wMat.Image.clone();
    if(1 == marked.channels()){
        cv::cvtColor(marked, marked, cv::COLOR_GRAY2BGR);
    }
    cv::Mat source = marked.clone();

    cv::Scalar roiColor(0, 255, 255);
    drawOutlinedRect(marked,
                     cv::Point((int)wMat.ROI_C1, (int)wMat.ROI_R1),
                     cv::Point((int)wMat.ROI_C2, (int)wMat.ROI_R2),
                     roiColor,
                     4);

    double biasUpper = GetSettingD(KEY_LEDBIAS(wMat.CameraIndex));
    double leakUpper = GetSettingD(KEY_LEAKAREA_THRES(wMat.CameraIndex));

    for(auto &info : wMat.Infos){
        cv::Scalar color = colorFromResult(info.ColorStr);
        if(info.LED_InnerRingFound){
            drawLedCoreMeasurement(marked, info, biasUpper, leakUpper);
        }
        else{
            drawBatchLeakOverlay(source, marked, info, leakUpper);
        }
        drawOutlinedRect(marked, info.rect, color, 3);

        std::string text = info.Classes + ":" + fixedPrecision(info.confidence);
        drawOutlinedText(marked, text, cv::Point(info.rect.x, textY(info.rect.y + 18, 18)),
                         0.6, color, 2);
        drawOutlinedText(marked, "V:" + std::to_string((int)info.Brightness),
                         cv::Point(info.rect.x, textY(info.rect.y + 38, 38)),
                         0.6, color, 2);
        drawOutlinedText(marked, "C:" + std::to_string((int)info.CCT),
                         cv::Point(info.rect.x, textY(info.rect.y + 58, 58)),
                         0.6, color, 2);
        if(isBiasInfo(info)){
            drawOutlinedRect(marked, info.rect, color, 5);
            drawOutlinedText(marked, ("Bias:" + fixedPrecision(info.LED_Bias) + "/Limit:" + fixedPrecision(biasUpper)),
                             cv::Point(info.rect.x, textY(info.rect.y + 78, 78)),
                             0.6, color, 2);
        }
        if(info.LED_InnerRingFound){
            drawOutlinedText(marked,
                             ("RingR:" + fixedPrecision(info.LED_InnerRingRadius)
                              + "/CoreR:" + fixedPrecision(info.LED_CoreRadius)),
                             cv::Point(info.rect.x, textY(info.rect.y + 98, 98)),
                             0.6, color, 2);
        }
        if(isLeakInfo(info)){
            drawOutlinedRect(marked, info.rect, color, 5);
            drawOutlinedText(marked, ("Leak:" + fixedPrecision(info.LED_LeakArea) + "/Limit:" + fixedPrecision(leakUpper)),
                             cv::Point(info.rect.x, textY(info.rect.y + 118, 118)),
                             0.6, color, 2);
        }
    }

    std::string title = "Result:" + resultName(wMat.Result).toStdString() +
                        " Cost:" + std::to_string(wMat.costTime) + "ms";
    drawOutlinedText(marked, title, cv::Point(10, 28), 0.8, colorFromResult(wMat.ColorStr), 2);

    wMat.Image = marked;
}


FormCameraLayout::FormCameraLayout(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::FormCameraLayout)
{
    ui->setupUi(this);
    layoutDisp = new QGridLayout(this);
    static auto labelShow1  = new QLabel();
    static auto labelShow2  = new QLabel();
    FormCameraPannel * pannel = new FormCameraPannel();
    {
        layoutDisp->addWidget(pannel,0,0,1,2);
        pannel->setFixedHeight(100);
    }

    int ReIdx = 1;
    int idx = 0;
    {
        layoutDisp->addWidget(labelShow1,1,ReIdx,1,1);
        labelShow1->setFixedHeight(12);
        labelShow1->setText(tr("Window Has been activated"));

        label[idx] = new HALLabel();
        layoutDisp->addWidget(label[idx],2,ReIdx,1,1);
        label[idx]->Init(label[idx]->width(), label[idx]->height());
        label[idx]->HalWindowIndex = 0;
        connect(label[idx],&HALLabel::activatedWindowIndex,[=](int index){
            CurrentWindowIndex = index;
            labelShow1->setText(tr("Window Has been activated"));
            labelShow2->setText(tr("---------------------"));
        });

        WrapMat::WinHandle().push_back(label[idx]);
    }

    ReIdx = 0;
    idx = 1;
    {
        layoutDisp->addWidget(labelShow2,1,ReIdx,1,1);
        labelShow2->setFixedHeight(12);
        labelShow2->setText(tr("---------------------"));

        label[idx] = new HALLabel();
        layoutDisp->addWidget(label[idx],2, ReIdx,1,1);
        label[idx]->Init(label[idx]->width(), label[idx]->height());
        label[idx]->HalWindowIndex = 1;
        connect(label[idx],&HALLabel::activatedWindowIndex,[=](int index){
            CurrentWindowIndex = index;
            labelShow1->setText(tr("---------------------"));
            labelShow2->setText(tr("Window Has been activated"));
        });

        WrapMat::WinHandle().push_back(label[idx]);
    }

    connect(pannel, &FormCameraPannel::loadImage, [=](QString Path){
        if(!isValidMapIdx(CurrentWindowIndex)){
            return;
        }
        Machine::Ins()->ContinueSnap[CurrentWindowIndex] = false;
        label[CurrentWindowIndex]->ReadImage(Path.toLocal8Bit().data());
    });

    connect(pannel, &FormCameraPannel::batchTestImages, [=](QString Path){
        if(!isValidMapIdx(CurrentWindowIndex)){
            return;
        }

        QDir sourceDir(Path);
        if(!sourceDir.exists()){
            FormHistory::Ins()->addInfo(tr("batch test directory does not exist"));
            return;
        }

        QStringList filters;
        filters << "*.png" << "*.jpg" << "*.jpeg" << "*.bmp";
        QFileInfoList imageFiles = sourceDir.entryInfoList(filters, QDir::Files, QDir::Name);
        if(imageFiles.isEmpty()){
            FormHistory::Ins()->addInfo(tr("no image found for batch test"));
            return;
        }
        QDir markedDir(sourceDir.filePath("marked"));
        markedDir.mkpath(".");

        Machine::Ins()->ContinueSnap[CurrentWindowIndex] = false;
        int okCount = 0;
        int ngCount = 0;
        int recheckCount = 0;
        int failCount = 0;
        int index = 0;
        FormHistory::Ins()->addInfo(tr("batch test start: ") + QString::number(imageFiles.size()));

        for(const QFileInfo &fileInfo : imageFiles){
            QCoreApplication::processEvents();

            WrapMat wMat;
            wMat.Image = cv::imread(fileInfo.absoluteFilePath().toLocal8Bit().data(), cv::IMREAD_UNCHANGED);
            if(wMat.Image.empty()){
                failCount++;
                FormHistory::Ins()->addInfo(tr("load image failed: ") + fileInfo.fileName());
                continue;
            }

            wMat.SnapDestination = "Check";
            wMat.SnapIndex = index++;
            wMat.CameraIndex = CurrentWindowIndex;

            try{
                auto startTick = clock64();
                auto windowLock = label[CurrentWindowIndex]->lockWindow();
                CvAlgrothim::Ins()->runCheckForBatch(wMat, label[CurrentWindowIndex]->GetHandle());
                wMat.costTime = clock64() - startTick;
                drawBatchResult(wMat);

                QString baseName = batchFileBaseName(fileInfo, wMat);
                QString outPath = markedDir.filePath(baseName);

                if(HAS_MASK(wMat.Result, WrapMat::RESULT::NG)){
                    ngCount++;
                }
                else if(HAS_MASK(wMat.Result, WrapMat::RESULT::RECHECK)){
                    recheckCount++;
                }
                else if(HAS_MASK(wMat.Result, WrapMat::RESULT::OK)){
                    okCount++;
                }
                else{
                    ngCount++;
                }

                if(!cv::imwrite(outPath.toLocal8Bit().data(), wMat.Image)){
                    failCount++;
                    FormHistory::Ins()->addInfo(tr("save marked image failed: ") + baseName);
                    continue;
                }
            }
            catch(std::exception &e){
                failCount++;
                FormHistory::Ins()->addInfo(fileInfo.fileName() + ": " + QString::fromLocal8Bit(e.what()));
            }
            catch(HalconCpp::HException &e){
                HalconCpp::HTuple error;
                e.ToHTuple(&error);
                failCount++;
                FormHistory::Ins()->addInfo(fileInfo.fileName() + ": " + QString::fromLocal8Bit(error.ToString().Text()));
            }
        }

        QString info = tr("batch test finished. OK:") + QString::number(okCount) +
                       tr(" NG:") + QString::number(ngCount) +
                       tr(" RECHECK:") + QString::number(recheckCount) +
                       tr(" Failed:") + QString::number(failCount) +
                       tr(" Save:") + sourceDir.filePath("marked");
        FormHistory::Ins()->addInfo(info);
    });
    
    connect(pannel, &FormCameraPannel::drawROI, [=](){
        double r1,c1,r2,c2;
        if(!isValidMapIdx(CurrentWindowIndex)){
            return;
        }
        if(Machine::Ins()->ContinueSnap[CurrentWindowIndex])
        {
            FormHistory::Ins()->addInfo(tr("stop continue snap to draw ROI"));
            return;
        }

        label[CurrentWindowIndex]->toDrawRetangle1(r1,c1,r2,c2);
        int mapIdx = CurrentWindowIndex;
        SetPrjS(KEY_RECT1_R1(mapIdx),QString::number(r1));
        SetPrjS(KEY_RECT1_R2(mapIdx),QString::number(r2));
        SetPrjS(KEY_RECT1_C1(mapIdx),QString::number(c1));
        SetPrjS(KEY_RECT1_C2(mapIdx),QString::number(c2));
        SAVE_ALL_CONFIG();
    });
    

    connect(pannel, &FormCameraPannel::snapImage, [=](void){
        if(!isValidMapIdx(CurrentWindowIndex)){
            return;
        }

#if 0
            auto &Evt = Machine::Ins()->threadCamera[CurrentWindowIndex].evt;
            Evt.setCommand("Display");
            //-1 will not store in buffer
            Evt.setIndex(-1);
            if(!Evt.State()){
                    Evt.SetEvent();
            }
#else
        if(0 == Machine::Ins()->RunntingState[CurrentWindowIndex]){
            Machine::Ins()->ContinueSnap[CurrentWindowIndex] = !Machine::Ins()->ContinueSnap[CurrentWindowIndex];
        }
        else
        {
            FormHistory::Ins()->addInfo(tr("device is running , can not snap!"));
        }
#endif
    });


    connect(pannel, &FormCameraPannel::testImage, [=](void){
        if(isValidMapIdx(CurrentWindowIndex)){
            Machine::Ins()->ContinueSnap[CurrentWindowIndex] = false;
            WrapMat wMat;
            label[CurrentWindowIndex]->toMat(wMat.Image);
            if(wMat.Image.empty()){
                FormHistory::Ins()->addInfo(tr("no image for test"));
                return;
            }
            wMat.SnapDestination = "Check";
            wMat.SnapIndex = -1;
            wMat.CameraIndex = CurrentWindowIndex;
            bool isOK = CvAlgrothim::Ins()->ListImage(wMat,IMAGE_IN);
            if(isOK)
            {
                FormHistory::Ins()->addInfo("Test Image clicked");
            }
        }
    });


}

void FormCameraLayout::Init()
{

}

FormCameraLayout::~FormCameraLayout()
{
    delete ui;
}


void FormCameraLayout::resizeEvent(QResizeEvent *event)
{
    return QWidget::resizeEvent(event);
}


void FormCameraLayout::DispImage(const WrapMat & Image,  int mapIdx, bool isShowResult)
{
    if(!isValidMapIdx(mapIdx)){
        return;
    }
    HalconCpp::HObject hLine1, hLine2 , hROI, hObj;
    try{
        HALKit::MatToHObj(Image.Image,hObj);
        HalconCpp::HTuple Handle = label[mapIdx]->GetHandle();

        double R1 = GetPrjD(KEY_RECT1_R1(Image.CameraIndex));
        double R2 = GetPrjD(KEY_RECT1_R2(Image.CameraIndex));
        double C1 = GetPrjD(KEY_RECT1_C1(Image.CameraIndex));
        double C2 = GetPrjD(KEY_RECT1_C2(Image.CameraIndex));
        HalconCpp::GenRectangle1(&hROI,R1,C1,R2,C2);

        if(isShowResult){
            //显示处理结果, 并不复制图片
            label[mapIdx]->dispObject(hObj, false, false);
            HalconCpp::SetColor(Handle, "cyan");
            HalconCpp::DispObj(hROI,Handle);

            for(auto & info : Image.Infos){
                QString StrResult;
                R1 = info.rect.y;
                C1 = info.rect.x;
                R2 = info.rect.y + info.rect.height;
                C2 = info.rect.x + info.rect.width;
                HalconCpp::GenRectangle1(&hROI,R1,C1,R2,C2);
                //HalconCpp::SetColor(Handle, "green");
                HalconCpp::SetColor(Handle, halconInfoColor(info));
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
                if(info.LED_LeakArea > 0.0){
                    StrResult = "Leak:"+QString::number(info.LED_LeakArea, 'f', 0);
                    HalconCpp::NewLine(Handle);
                    HalconCpp::GetTposition(Handle, &Row, &Col);
                    HalconCpp::SetTposition(Handle, Row,C1+1);
                    HalconCpp::WriteString(Handle,StrResult.toStdString().c_str());
                }
            }

            HalconCpp::SetColor(Handle, Image.ColorStr.c_str());
            HalconCpp::SetTposition(Handle,10,10);
            QString Title = tr("Checking LED Number is ") + QString::number(Image.SnapIndex) + tr(" and cost time is ") + QString::number(Image.costTime) + "ms";
            HalconCpp::WriteString(Handle,Title.toStdString().c_str());
        }
        else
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

            label[mapIdx]->dispObject(hObj);
            HalconCpp::SetColor(Handle, "red");
            HalconCpp::DispObj(hLine1,Handle);
            HalconCpp::DispObj(hLine2,Handle);
            HalconCpp::SetColor(Handle, "cyan");
            HalconCpp::DispObj(hROI,Handle);


            for(auto & info : Image.Infos){
                QString StrResult;
                R1 = info.rect.y;
                C1 = info.rect.x;
                R2 = info.rect.y + info.rect.height;
                C2 = info.rect.x + info.rect.width;
                HalconCpp::GenRectangle1(&hROI,R1,C1,R2,C2);
                HalconCpp::SetColor(Handle, halconInfoColor(info));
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
                if(info.LED_LeakArea > 0.0){
                    StrResult = "Leak:"+QString::number(info.LED_LeakArea, 'f', 0);
                    HalconCpp::NewLine(Handle);
                    HalconCpp::GetTposition(Handle, &Row, &Col);
                    HalconCpp::SetTposition(Handle, Row,C1+1);
                    HalconCpp::WriteString(Handle,StrResult.toStdString().c_str());
                }
            }
        }

        //多重缓冲
        label[mapIdx]->FlushBuffer();
    }
    catch(std::exception & e){
        FormHistory::Ins()->addInfo(e.what());
    }
}
