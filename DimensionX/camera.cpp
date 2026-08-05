#include <pch.h>
#include "camera.h"
#include "formhistory.h"
#include "../third_party/DimensionCamera/DimensionCamera.h"
#include "machine.h"
#include "cvalgrothim.h"

#ifndef CAM_LIBRARY
#endif

using namespace cv;

DimensionCamera* Cam = nullptr;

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
    }
}

size_t Camera::OpenGrabber(double ExposureTime)
{
    std::lock_guard<std::mutex> lck(mtx[0]);
    std::lock_guard<std::mutex> lck1(mtx[1]);
    (void)ExposureTime;

    cameraQty = 0;
    vendorNames.clear();
    try{
        if(nullptr != Cam){
            delete Cam;
        }
        Cam = new DimensionCamera();
        DimensionCamera::DStringList Info,ValueList;
        Cam->InfoFramegrabber("SDK","info_boards", &Info, &ValueList);

        for (auto& dc : Cam->getCameraInfoByVendorNameCameraMap()) {
            cameraQty += dc.second->HandleList.size();
            vendorNames.push_back(dc.first);
            for (auto& hl : dc.second->HandleList) {
                //snap by software
                //set snap method
                // printf_s(" device address is %p\n", hl.Handle);
                dc.second->OpenFramegrabberSimgple(&hl, "line0");
            }
        }
    }catch(std::exception & e)
    {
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
    std::lock_guard<std::mutex> lck(mtx[index]);
    DimensionCamera::Image_View CamImage;
    try{
        CV_Assert(nullptr != Cam);
        auto dc = Cam->getCameraInfoByVendorNameCameraMap()[vendorNames.at(0)];
        if(nullptr == dc){
            return false;
        }
        if( dc->GrabImage(dc->HandleList.at(index).Handle,&CamImage)){
            if((nullptr == CamImage.data) || (0==CamImage.height) || (0==CamImage.width)){
               // throw std::exception("image is empty");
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
            return true;
        }
        else{
            return false;
        }
    }
    catch(std::exception & e)
    {
        char msg[128];
        sprintf_s(msg," function %s at line: %d  error type: %s ", __FUNCTION__,__LINE__, e.what());
        std::string ErrorPos =std::string("DimX Error:") + msg;
        std::cout << ErrorPos <<std::endl;
        throw std::exception(ErrorPos.c_str());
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
















