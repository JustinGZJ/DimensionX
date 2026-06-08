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

static void drawBatchResult(WrapMat &wMat)
{
    if(wMat.Image.empty()){
        return;
    }

    cv::Mat marked = wMat.Image.clone();
    if(1 == marked.channels()){
        cv::cvtColor(marked, marked, cv::COLOR_GRAY2BGR);
    }

    cv::Scalar roiColor(255, 255, 0);
    cv::rectangle(marked,
                  cv::Point((int)wMat.ROI_C1, (int)wMat.ROI_R1),
                  cv::Point((int)wMat.ROI_C2, (int)wMat.ROI_R2),
                  roiColor,
                  2);

    for(auto &info : wMat.Infos){
        cv::Scalar color = colorFromResult(info.ColorStr);
        cv::rectangle(marked, info.rect, color, 2);

        std::string text = info.Classes + ":" + fixedPrecision(info.confidence);
        cv::putText(marked, text, cv::Point(info.rect.x, textY(info.rect.y + 18, 18)),
                    cv::FONT_HERSHEY_SIMPLEX, 0.55, color, 1);
        cv::putText(marked, "V:" + std::to_string((int)info.Brightness),
                    cv::Point(info.rect.x, textY(info.rect.y + 36, 36)),
                    cv::FONT_HERSHEY_SIMPLEX, 0.55, color, 1);
        cv::putText(marked, "C:" + std::to_string((int)info.CCT),
                    cv::Point(info.rect.x, textY(info.rect.y + 54, 54)),
                    cv::FONT_HERSHEY_SIMPLEX, 0.55, color, 1);
    }

    std::string title = "Result:" + resultName(wMat.Result).toStdString() +
                        " Cost:" + std::to_string(wMat.costTime) + "ms";
    cv::putText(marked, title, cv::Point(10, 28), cv::FONT_HERSHEY_SIMPLEX,
                0.8, colorFromResult(wMat.ColorStr), 2);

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

        // 创建结果分类子目录
        QDir okDir(sourceDir.filePath("marked/OK"));
        QDir ngDir(sourceDir.filePath("marked/NG"));
        QDir recheckDir(sourceDir.filePath("marked/RECHECK"));

        okDir.mkpath(".");
        ngDir.mkpath(".");
        recheckDir.mkpath(".");

        // 在NG目录下创建按原因分类的子目录
        QDir ngNotFoundDir(sourceDir.filePath("marked/NG/NotFound"));
        QDir ngClassScratchDir(sourceDir.filePath("marked/NG/ClassNG_Scratch"));
        QDir ngClassLeakDir(sourceDir.filePath("marked/NG/ClassNG_Leak"));
        QDir ngClassLightOffDir(sourceDir.filePath("marked/NG/ClassNG_LightOff"));
        QDir ngClassAbnormalDir(sourceDir.filePath("marked/NG/ClassNG_Abnormal"));
        QDir ngClassDamagedDir(sourceDir.filePath("marked/NG/ClassNG_Damaged"));
        QDir ngClassOtherDir(sourceDir.filePath("marked/NG/ClassNG_Other"));
        QDir ngBrightDir(sourceDir.filePath("marked/NG/Bright"));
        QDir ngNoLedDir(sourceDir.filePath("marked/NG/NoLED"));
        QDir ngBiasDir(sourceDir.filePath("marked/NG/Bias"));
        QDir ngLeakDir(sourceDir.filePath("marked/NG/Leak"));
        QDir ngOtherDir(sourceDir.filePath("marked/NG/Other"));

        ngNotFoundDir.mkpath(".");
        ngClassScratchDir.mkpath(".");
        ngClassLeakDir.mkpath(".");
        ngClassLightOffDir.mkpath(".");
        ngClassAbnormalDir.mkpath(".");
        ngClassDamagedDir.mkpath(".");
        ngClassOtherDir.mkpath(".");
        ngBrightDir.mkpath(".");
        ngNoLedDir.mkpath(".");
        ngBiasDir.mkpath(".");
        ngLeakDir.mkpath(".");
        ngOtherDir.mkpath(".");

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
                CvAlgrothim::Ins()->runCheckForBatch(wMat, label[CurrentWindowIndex]->GetHandle());
                wMat.costTime = clock64() - startTick;
                drawBatchResult(wMat);

                // 根据检测结果确定保存目录
                QString outPath;
                QString baseName = fileInfo.completeBaseName() + ".jpg";

                if(HAS_MASK(wMat.Result, WrapMat::RESULT::NG)){
                    // 分析NG原因并分类
                    QString ngReason = getNGReason(wMat);
                    if(ngReason == "NotFound"){
                        outPath = ngNotFoundDir.filePath(baseName);
                    }
                    else if(ngReason == "ClassNG_Scratch"){
                        outPath = ngClassScratchDir.filePath(baseName);
                    }
                    else if(ngReason == "ClassNG_Leak"){
                        outPath = ngClassLeakDir.filePath(baseName);
                    }
                    else if(ngReason == "ClassNG_LightOff"){
                        outPath = ngClassLightOffDir.filePath(baseName);
                    }
                    else if(ngReason == "ClassNG_Abnormal"){
                        outPath = ngClassAbnormalDir.filePath(baseName);
                    }
                    else if(ngReason == "ClassNG_Damaged"){
                        outPath = ngClassDamagedDir.filePath(baseName);
                    }
                    else if(ngReason == "ClassNG_Other"){
                        outPath = ngClassOtherDir.filePath(baseName);
                    }
                    else if(ngReason == "Bright"){
                        outPath = ngBrightDir.filePath(baseName);
                    }
                    else if(ngReason == "NoLED"){
                        outPath = ngNoLedDir.filePath(baseName);
                    }
                    else if(ngReason == "Bias"){
                        outPath = ngBiasDir.filePath(baseName);
                    }
                    else if(ngReason == "Leak"){
                        outPath = ngLeakDir.filePath(baseName);
                    }
                    else{
                        outPath = ngOtherDir.filePath(baseName);
                    }
                    ngCount++;
                }
                else if(HAS_MASK(wMat.Result, WrapMat::RESULT::RECHECK)){
                    outPath = recheckDir.filePath(baseName);
                    recheckCount++;
                }
                else if(HAS_MASK(wMat.Result, WrapMat::RESULT::OK)){
                    outPath = okDir.filePath(baseName);
                    okCount++;
                }
                else{
                    outPath = ngOtherDir.filePath(baseName);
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
                HalconCpp::SetColor(Handle, info.ColorStr.c_str());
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
                HalconCpp::SetColor(Handle, info.ColorStr.c_str());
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
        }

        //多重缓冲
        label[mapIdx]->FlushBuffer();
    }
    catch(std::exception & e){
        FormHistory::Ins()->addInfo(e.what());
    }
}
