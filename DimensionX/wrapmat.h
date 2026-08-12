#ifndef WRAPMAT_H
#define WRAPMAT_H

#include <opencv.hpp>
#include "./widgets/hallabel.h"


/*

*/
#define IMAGE_IN 0
#define IMAGE_OUT 1
#define MAX_CAMERA 8
class WrapMat
{
public:
    enum RESULT{
        UNCHECK = 0,
        NG = (1<<0),
        OK = (1<<1),
        RECHECK = (1<<2),
        EMPTY = (1<<3),
        NG_LOST_CAM = (1<<4)
    };
    class Info{
    public:
        //temperature color
        double CCT = 3000;
        double Brightness = 0;
        double confidence = 0.0;
        double LED_Bias = 0.0;// LED 偏心距离
        double LED_LeakArea = 0.0; //LED 漏光面积
        bool LED_InnerRingFound = false;
        bool LED_CoreFound = false;
        cv::Point2d LED_InnerRingCenter = cv::Point2d(-1.0, -1.0);
        cv::Point2d LED_CoreCenter = cv::Point2d(-1.0, -1.0);
        double LED_InnerRingRadius = 0.0;
        double LED_CoreRadius = 0.0;
        std::vector<std::vector<cv::Point>> LED_LeakContours;
        double OverLapRatio = 0.0;
        cv::Rect rect;
        cv::Scalar Color;
        std::string ColorStr = "red";
        std::string Classes;
        int ClassesID = 0;
    };
public:
    WrapMat();
    ~WrapMat(){
        Image.release();
        SnapDestination.clear();
        ResultStr.clear();
        ColorStr.clear();
        Infos.clear();
        TotalInfos.clear();
    }
    long long timeStampSnap = 0, timeStampEvt = 0;

#if 0
    WrapMat(const WrapMat &wMat)
    {
        this->SnapDestination=wMat.SnapDestination;
        this->SnapIndex=wMat.SnapIndex;
        this->CameraIndex = wMat.CameraIndex;
        this->Result=wMat.Result;
        this->Infos=wMat.Infos;
        this->Image = wMat.Image.clone();
        this->costTime = wMat.costTime;
        ROI_R1 = wMat.ROI_R1;
        ROI_C1 = wMat.ROI_C1;
        ROI_R2 = wMat.ROI_R2;
        ROI_C2 = wMat.ROI_C2;
    }
#endif
    cv::Mat Image;
    //slection the method of image dealing, Display or Check, Display is just display image on the screen
    std::string SnapDestination = "Display"; //just to display or need check?
    //konw the serials of triiger, normally, 1 2 3 4 5...
    //if lost data, may be 1 3 4 5 ... so I konw that number 2 is absent
    int SnapIndex = 0; //the number of snap index
    //witch camera
    int CameraIndex = 0; //witch cmaera
    //the roi of check, if destination in roi, it will get result
    double ROI_R1 = 0.0;
    double ROI_C1 = 0.0;
    double ROI_R2 = 0.0;
    double ROI_C2 = 0.0;

    //if the image is need check, how much time will be cost
    unsigned long long costTime = 0;
    bool isNeedCheck = false;
    bool isRecheckImage = false;
    int Result = (int)UNCHECK;
    QString ResultStr = "";
    //total not bbox
    std::string ColorStr = "red";
    //Infos is using for check, and TotalInfos is for save image
    std::vector<Info> Infos;
    std::vector<Info> TotalInfos;

    static std::vector<std::string> &getClassesOK(){
        static std::vector<std::string> strs;
        return strs;
    }

    static std::vector<std::string> &getClassesNG(){
        static std::vector<std::string> strs;
        return strs;
    }

    static std::vector<std::string> &getClassesRecheck(){
        static std::vector<std::string> strs;
        return strs;
    }

    //映射了一些点
    static std::vector<HALLabel*> &WinHandle(){
        static std::vector<HALLabel*> handles ;
        return handles;
    }

    static std::vector<int> &CameraResults(){
        static std::vector<int> handles = std::vector<int>(MAX_CAMERA);
        return handles;
    }

    static bool contains(const std::vector<std::string>& items, const std::string& item) {
        return std::find(items.begin(), items.end(), item) != items.end();
    }

};

#endif // WRAPMAT_H
