#include <pch.h>
#include "camera.h"
#include "formhistory.h"
#include "../third_party/DimensionCamera/DimensionCamera.h"
#include "machine.h"
#include "cvalgrothim.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QTextStream>
#include <atomic>

#ifndef CAM_LIBRARY
#endif

using namespace cv;

DimensionCamera* Cam = nullptr;

namespace {
std::mutex cameraLogMutex;
std::atomic_bool firstSuccessfulGrabLogged[MAX_DEVICE_NUM];

void logCameraDiagnostic(const QString& message)
{
    const QString timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss.zzz");
    const QString entry = QString("[%1] [thread=0x%2] %3")
                              .arg(timestamp)
                              .arg(reinterpret_cast<quintptr>(QThread::currentThreadId()), 0, 16)
                              .arg(message);

    std::lock_guard<std::mutex> lock(cameraLogMutex);
    const QString logDirectory = QCoreApplication::applicationDirPath() + "/log";
    QDir().mkpath(logDirectory);

    QFile logFile(logDirectory + "/camera_debug.log");
    if(logFile.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)){
        QTextStream stream(&logFile);
        stream.setEncoding(QStringConverter::Utf8);
        stream << entry << Qt::endl;
    }
}

QString cameraName(DimensionCamera* camera, DimensionCamera::DimInfo* info)
{
    if(nullptr == camera || nullptr == info){
        return {};
    }

    const char* sdkName = camera->getCameraName(info);
    if(nullptr != sdkName && '\0' != sdkName[0]){
        return QString::fromUtf8(sdkName);
    }
    return QString::fromStdString(info->UsrName);
}
}

Camera::Camera() {
    Buffer.resize(MAX_DEVICE_NUM);
}

Camera::~Camera(){
    Close();
    Buffer.clear();
}


void Camera::Close()
{
    if(nullptr != Cam){
        delete Cam;
        Cam = nullptr;
    }
    cameraQty = 0;
    vendorNames.clear();
}

size_t Camera::OpenGrabber(double ExposureTime)
{
    std::lock_guard<std::mutex> lck(mtx[0]);
    std::lock_guard<std::mutex> lck1(mtx[1]);

    cameraQty = 0;
    vendorNames.clear();
    for(auto& successLogged : firstSuccessfulGrabLogged){
        successLogged.store(false);
    }
    logCameraDiagnostic(QString("OpenGrabber begin: exposure=%1, trigger=line0").arg(ExposureTime));
    try{
        if(nullptr != Cam){
            delete Cam;
            Cam = nullptr;
        }
        Cam = new DimensionCamera();
        DimensionCamera::DStringList Info,ValueList;
        Cam->InfoFramegrabber("SDK","info_boards", &Info, &ValueList);

        QStringList sdkInfo;
        QStringList sdkValues;
        for(const auto& value : Info){
            sdkInfo.append(QString::fromStdString(value));
        }
        for(const auto& value : ValueList){
            sdkValues.append(QString::fromStdString(value));
        }
        logCameraDiagnostic(QString("InfoFramegrabber complete: info=[%1], values=[%2], vendorGroups=%3")
                                .arg(sdkInfo.join(" | "), sdkValues.join(" | "))
                                .arg(Cam->getCameraInfoByVendorNameCameraMap().size()));

        for (auto& dc : Cam->getCameraInfoByVendorNameCameraMap()) {
            if(nullptr == dc.second){
                logCameraDiagnostic(QString("Vendor '%1' returned a null camera object")
                                        .arg(QString::fromStdString(dc.first)));
                continue;
            }

            cameraQty += dc.second->HandleList.size();
            vendorNames.push_back(dc.first);
            logCameraDiagnostic(QString("Vendor '%1': deviceCount=%2")
                                    .arg(QString::fromStdString(dc.first))
                                    .arg(dc.second->HandleList.size()));
            for (size_t deviceListIndex = 0; deviceListIndex < dc.second->HandleList.size(); ++deviceListIndex) {
                auto& hl = dc.second->HandleList[deviceListIndex];
                //snap by software
                //set snap method
                // printf_s(" device address is %p\n", hl.Handle);
                const int openResult = dc.second->OpenFramegrabberSimgple(&hl, "line0");
                const QString detectedName = cameraName(dc.second, &hl);
                logCameraDiagnostic(
                    QString("Device: vendorGroup='%1', listIndex=%2, sdkName='%3', usrName='%4', "
                            "deviceVendor='%5', devIndex=%6, handle=0x%7, payload=%8, color=%9, "
                            "bayerLayout=%10, openResult=%11, errorInfo='%12'")
                        .arg(QString::fromStdString(dc.first))
                        .arg(deviceListIndex)
                        .arg(detectedName)
                        .arg(QString::fromStdString(hl.UsrName))
                        .arg(QString::fromStdString(hl.Vendor))
                        .arg(hl.DevIndex)
                        .arg(reinterpret_cast<quintptr>(hl.Handle), 0, 16)
                        .arg(hl.payLoadSize)
                        .arg(hl.isColor() ? "true" : "false")
                        .arg(hl.bayerLayout)
                        .arg(openResult)
                        .arg(QString::fromStdString(hl.ErrorInfo)));
            }
        }
        logCameraDiagnostic(QString("OpenGrabber complete: detectedCameraCount=%1").arg(cameraQty));
    }catch(std::exception & e)
    {
        logCameraDiagnostic(QString("OpenGrabber exception: %1").arg(QString::fromLocal8Bit(e.what())));
        FormHistory::Ins()->addInfo(QString::fromLocal8Bit(e.what()));
    }
    return cameraQty;
}



bool Camera::GrabImage(HalconCpp::HObject & Image, int index)
{
    (void)Image;
    (void)index;
    return false;
}

bool Camera::GrabImage(cv::Mat & Image, int index)
{
    if(index < 0 || index >= MAX_DEVICE_NUM){
        logCameraDiagnostic(QString("GrabImage rejected invalid internal index=%1").arg(index));
        std::cerr << "Camera::GrabImage: invalid camera index " << index << std::endl;
        return false;
    }

    std::lock_guard<std::mutex> lck(mtx[index]);
    DimensionCamera::Image_View CamImage;
    try{
        if(nullptr == Cam){
            logCameraDiagnostic(QString("GrabImage failed: camera object is null, internalIndex=%1").arg(index));
            std::cerr << "Camera::GrabImage: camera is not initialized" << std::endl;
            return false;
        }

        DimensionCamera* dc = nullptr;
        DimensionCamera::DimInfo* cameraInfo = nullptr;
        const std::string cameraName = std::to_string(index + 1);
        QStringList detectedCameraNames;
        auto& cameraMap = Cam->getCameraInfoByVendorNameCameraMap();
        for(const auto& vendorName : vendorNames){
            const auto it = cameraMap.find(vendorName);
            if(it == cameraMap.end() || nullptr == it->second){
                continue;
            }

            for(auto& handleInfo : it->second->HandleList){
                const QString detectedCameraName = ::cameraName(it->second, &handleInfo);
                detectedCameraNames.append(detectedCameraName);
                if(detectedCameraName == QString::fromStdString(cameraName)){
                    dc = it->second;
                    cameraInfo = &handleInfo;
                    break;
                }
            }

            if(nullptr != cameraInfo){
                break;
            }
        }

        if(nullptr == dc || nullptr == cameraInfo){
            const QString errorInfo = QObject::tr("Camera named '%1' was not found. Detected names: [%2]")
                                          .arg(QString::fromStdString(cameraName),
                                               detectedCameraNames.join(", "));
            logCameraDiagnostic(QString("GrabImage lookup failed: internalIndex=%1, expectedName='%2', "
                                        "detectedNames=[%3], detectedCameraCount=%4")
                                    .arg(index)
                                    .arg(QString::fromStdString(cameraName), detectedCameraNames.join(", "))
                                    .arg(cameraQty));
            FormHistory::Ins()->addInfo(errorInfo);
            std::cerr << errorInfo.toStdString() << std::endl;
            return false;
        }

        if(nullptr == cameraInfo->Handle){
            const QString errorInfo = QObject::tr("Camera named '%1' has a null handle")
                                          .arg(QString::fromStdString(cameraName));
            logCameraDiagnostic(QString("GrabImage failed: internalIndex=%1, expectedName='%2', null handle")
                                    .arg(index)
                                    .arg(QString::fromStdString(cameraName)));
            FormHistory::Ins()->addInfo(errorInfo);
            return false;
        }

        if(dc->GrabImage(cameraInfo->Handle, &CamImage)){
            if((nullptr == CamImage.data) || (0==CamImage.height) || (0==CamImage.width)){
                logCameraDiagnostic(QString("GrabImage returned invalid image: name='%1', data=0x%2, "
                                            "width=%3, height=%4, channels=%5")
                                        .arg(QString::fromStdString(cameraName))
                                        .arg(reinterpret_cast<quintptr>(CamImage.data), 0, 16)
                                        .arg(CamImage.width)
                                        .arg(CamImage.height)
                                        .arg(CamImage.channel));
                std::cerr << "Camera::GrabImage: camera returned an empty image" << std::endl;
                return false;
            }
            if((Image.rows != CamImage.height) || (Image.cols != CamImage.width) || (Image.channels() != CamImage.channel))
            {
                if(1==CamImage.channel){
                    Image = cv::Mat(CamImage.height,CamImage.width, CV_8UC1,cv::Scalar(0));
                }
                else{
                    Image = cv::Mat(CamImage.height,CamImage.width, CV_8UC3,cv::Scalar(0));
                }
            }
            size_t ImageSize = Image.rows*Image.cols*Image.channels();
            memcpy(Image.data,CamImage.data, ImageSize);
            if(!firstSuccessfulGrabLogged[index].exchange(true)){
                logCameraDiagnostic(QString("First GrabImage success: internalIndex=%1, name='%2', "
                                            "width=%3, height=%4, channels=%5, bytes=%6")
                                        .arg(index)
                                        .arg(QString::fromStdString(cameraName))
                                        .arg(CamImage.width)
                                        .arg(CamImage.height)
                                        .arg(CamImage.channel)
                                        .arg(ImageSize));
            }
            return true;
        }
        else{
            logCameraDiagnostic(QString("GrabImage SDK returned false: internalIndex=%1, name='%2', "
                                        "vendor='%3', devIndex=%4, handle=0x%5")
                                    .arg(index)
                                    .arg(QString::fromStdString(cameraName))
                                    .arg(QString::fromStdString(cameraInfo->Vendor))
                                    .arg(cameraInfo->DevIndex)
                                    .arg(reinterpret_cast<quintptr>(cameraInfo->Handle), 0, 16));
            FormHistory::Ins()->addInfo(
                QObject::tr("Camera named '%1' was found, but GrabImage returned false")
                    .arg(QString::fromStdString(cameraName)));
            return false;
        }
    }
    catch(std::exception & e)
    {
        logCameraDiagnostic(QString("GrabImage exception: internalIndex=%1, error='%2'")
                                .arg(index)
                                .arg(QString::fromLocal8Bit(e.what())));
        std::cerr << "Camera::GrabImage(" << index << ") failed: " << e.what() << std::endl;
        return false;
    }
}

size_t Camera::getCameraQty()
{
    if(nullptr == Cam){
        return 0;
    }
    return cameraQty;
}


ThreadCamera::ThreadCamera(QObject *parent)
    : QThread{parent}
{

}


//似乎qt的多线程并不好用，winapi能最大效率核心
unsigned int threadSnap(void *p){
    auto * pDlg = reinterpret_cast<ThreadCamera*>(p);
    auto & evt = pDlg->evt;
    int CameraIndex = pDlg->CameraIndex;
    while(true){
        ::WaitForSingleObject(evt.get(), INFINITE);
        WrapMat wrapMat;
        try{

#if 0
        QString Info = "抓取相机为:" + QString::number(CameraIndex);
        FormHistory::Ins()->addInfo(Info);
        evt.ResetEvent();
        Camera::Ins()->GrabImage(wrapMat.Image, CameraIndex);
        continue;
#endif
            //是不是考虑加进色温？
            if(true == Camera::Ins()->GrabImage(wrapMat.Image, CameraIndex)){
                wrapMat.timeStampSnap = clock64();
                wrapMat.timeStampEvt = evt.timeStampEvt;

                wrapMat.SnapDestination = evt.getCommand();
                if(wrapMat.SnapDestination == "Recheck"){
                    wrapMat.isRecheckImage = true;
                }
                else if("Display" == wrapMat.SnapDestination){
                    wrapMat.SnapIndex = evt.getIndex();
                    wrapMat.isRecheckImage = false;
                }
                else{
                    wrapMat.isRecheckImage = false;
                    wrapMat.SnapIndex=evt.getIndex() + evt.getExtraData1() - evt.getExtraData();
                }
                wrapMat.CameraIndex=CameraIndex;
                //CvAlgrothim::Ins()->addMat(wrapMat);
                CvAlgrothim::Ins()->ListImage(wrapMat,IMAGE_IN);
            }
            else
            {
                Machine::Ins()->ContinueSnap[CameraIndex] = false;// !Machine::Ins()->ContinueSnap[CurrentWindowIndex];
                Camera::Ins()->OpenGrabber();
                wrapMat.Result = WrapMat::RESULT::NG_LOST_CAM;
                QString ErrorInfo = QObject::tr("Snap image failed and will label NG to this LED, camera index is ") + QString::number(1+CameraIndex);
                FormHistory::Ins()->addInfo(ErrorInfo);
            }
        }catch(std::exception &e ){
            Machine::Ins()->ContinueSnap[CameraIndex] = false;// !Machine::Ins()->ContinueSnap[CurrentWindowIndex];
            Camera::Ins()->OpenGrabber();
            FormHistory::Ins()->addInfo(QString::fromLocal8Bit(e.what()));
            wrapMat.Result = WrapMat::RESULT::NG_LOST_CAM;
        }

        if(evt.getExtraData() > 1){
            evt.extraDataSubToZero();
        }
        else
        {
            evt.ResetEvent();
        }
    }
    return 0;
}



void ThreadCamera::run(){
#if 1
    auto  Handle = (HANDLE)_beginthreadex(nullptr, 0, threadSnap, this, 0, 0);
    SetThreadPriority(Handle, THREAD_PRIORITY_TIME_CRITICAL );

#else
    while(!globalStop){
        ::WaitForSingleObject(evt.get(), INFINITE);
        WrapMat wrapMat;
        try{

#if 0
        QString Info = "抓取相机为:" + QString::number(CameraIndex);
        FormHistory::Ins()->addInfo(Info);
        evt.ResetEvent();
        Camera::Ins()->GrabImage(wrapMat.Image, CameraIndex);
        continue;
#endif
            if(true == Camera::Ins()->GrabImage(wrapMat.Image, CameraIndex)){
                wrapMat.SnapDestination = evt.getCommand();
                if(wrapMat.SnapDestination == "Recheck"){
                    wrapMat.isRecheckImage = true;
                }
                else if("Display" == wrapMat.SnapDestination){
                    wrapMat.SnapIndex = evt.getIndex();
                    wrapMat.isRecheckImage = false;
                }
                else{
                    wrapMat.isRecheckImage = false;
                    wrapMat.SnapIndex=evt.getIndex() + evt.getExtraData1() - evt.getExtraData();
                }
                wrapMat.CameraIndex=CameraIndex;
                //CvAlgrothim::Ins()->addMat(wrapMat);
                CvAlgrothim::Ins()->ListImage(wrapMat,IMAGE_IN);
            }
            else
            {
                Machine::Ins()->ContinueSnap[CameraIndex] = false;// !Machine::Ins()->ContinueSnap[CurrentWindowIndex];
                Camera::Ins()->OpenGrabber();
                wrapMat.Result = WrapMat::RESULT::NG_LOST_CAM;
                QString ErrorInfo = tr("Snap image failed and will label NG to this LED, camera index is ") + QString::number(1+CameraIndex);
                FormHistory::Ins()->addInfo(ErrorInfo);
            }
        }catch(std::exception &e ){
            Machine::Ins()->ContinueSnap[CameraIndex] = false;// !Machine::Ins()->ContinueSnap[CurrentWindowIndex];
            Camera::Ins()->OpenGrabber();
            FormHistory::Ins()->addInfo(QString::fromLocal8Bit(e.what()));
            wrapMat.Result = WrapMat::RESULT::NG_LOST_CAM;
        }

        if(evt.getExtraData() > 1){
            evt.extraDataSubToZero();
        }
        else
        {
            evt.ResetEvent();
        }
    }
#endif
}
















