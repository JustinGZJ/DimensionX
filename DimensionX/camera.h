#ifndef CAMERA_H
#define CAMERA_H

#include <opencv.hpp>
#include <halconcpp/HalconCpp.h>
#include <mutex>
#include "Style.h"
#include <QThread>
#include <mevent.h>
#include <wrapmat.h>

class Camera
{
public:
    //对于无法重复利用的硬件资源也用单例模式
    SINGLETON(Camera)
    Camera();
    ~Camera();
    std::vector<cv::Mat> Buffer;
    size_t OpenGrabber(double ExposureTime = 200);
    size_t getCameraQty();
    bool GrabImage(cv::Mat & Image, int CamIndex = 0);
    void Close();
private:
    size_t cameraQty = 0;
    std::vector<std::string> vendorNames;

public:
    bool GrabImage(HalconCpp::HObject & Image, int index = 0);
private:
    std::mutex mtx[16];
    HalconCpp::HTuple hv_AcqHandle;
};


//额外的，使用多线程进行挂起相机
class ThreadCamera : public QThread
{
    Q_OBJECT
public:
    explicit ThreadCamera(QObject *parent = nullptr);
    virtual void run();
    int CameraIndex = 0;
    MEvent evt;
   // void eventSnap(WrapMat Image);
};


#endif // CAMERA_H
