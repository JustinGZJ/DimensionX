#ifndef CVALGROTHIM_H
#define CVALGROTHIM_H
#include "../third_party/VinoRT/VinoRT.h"
#include "./widgets/hallabel.h"
#include "Style.h"
#include "wrapmat.h"
#include <cmath>
#include <algorithm>
#include <QThread>




struct CheckLeakPara
{
    HalconCpp::HObject ho_Image;
    HalconCpp::HTuple winHandle;
    double CircleThreshold = 0.5;
    double CircleArea = 120;
    double OpenCircleVal = 4.5;
    double CheckPercent = 0.70;

    double DistanceThreshold = 32;
    double LeakAreaThreshold = 90;
    bool EnableBiasCheck = true;
    bool EnableLeakCheck = true;
    //return
    bool isOK = 1;
    double LeakArea = 0.0;
    double BiasDis = 0.0;
    std::string ErrorInfo;
};



class CvAlgrothim : public QThread
{
    Q_OBJECT
public:
    SINGLETON(CvAlgrothim)

    CvAlgrothim(QObject* parent=0):QThread(parent){}
    void DispImage(const WrapMat & Image, HALLabel *label);
    void DispResult( WrapMat & Image, HALLabel *label, bool isShowResult = false);
    std::string InitRuntime(std::string onnxFile = "./DL/best.onnx",std::string labelFile = "./DL/classes.txt");
    bool LoadInferOK(){return isLoadInferOK;}
    void runCheck(WrapMat & wrapMat, HalconCpp::HTuple Handle);
    void runCheckForBatch(WrapMat & wrapMat, HalconCpp::HTuple Handle);
 //   void addMat(const WrapMat & wMat);

    void _run();
    std::vector<std::string> getDetectionClasses();
    std::vector<std::string> getSegmetionClasses();
    bool isBufferEmpty(int mapIdx);
    bool tryTakeResult(WrapMat &wrapMat);


    std::mutex mtx_Result;
    std::mutex mtx_Infer;
    std::list<WrapMat> lst_Result;
    //if out is ok true else false
    bool ListImage(WrapMat & wrapMat, int Sel = IMAGE_IN);
   // bool isListImageEmpty();
    static void CCTToRGB(int kelvin, int *r, int *g, int *b) {
        double tmpCalc = 0;
        auto tmpKelvin = kelvin;
        if(tmpKelvin < 1000)
        {
            tmpKelvin = 1000;
        }

        if(tmpKelvin > 40000)
        {
            tmpKelvin = 40000;
        }

        tmpKelvin = tmpKelvin/100;

        /*----#red----------------------------------------------------------------------------*/
        if(tmpKelvin <= 66)
        {
            *r = 255;
        }
        else
        {
            tmpCalc = tmpKelvin - 60;
            tmpCalc = 329.698727446 * (pow(tmpCalc,-0.1332047592));
            *r = tmpCalc;
            if(*r <0)
            {
                *r = 0;
            }

            if(*r > 255)
            {
                *r = 255;
            }

        }

        /*----#green----------------------------------------------------------------------------*/
        if(tmpKelvin <= 66)
        {
            tmpCalc = tmpKelvin;
            tmpCalc = 99.4708025861 * log(tmpCalc) - 161.1195681661;
            *g = tmpCalc;

            if(*g < 0)
            {
                *g = 0;
            }

            if(*g > 255)
            {
                *g = 255;
            }

        }
        else
        {
            tmpCalc = tmpKelvin - 60;
            tmpCalc = 288.1221695283 * (pow(tmpCalc,-0.0755148492));
            *g = tmpCalc;

            if(*g < 0)
            {
                *g = 0;
            }

            if(*g > 255)
            {
                *g = 255;
            }


        }

        /*----#blue----------------------------------------------------------------------------*/

        if(tmpKelvin >= 66)
        {
            *b = 255;
        }
        else if(tmpKelvin <= 19)
        {
            *b = 0;
        }
        else
        {
            tmpCalc = tmpKelvin - 10;
            tmpCalc = 138.5177312231 * log(tmpCalc) - 305.0447927307;
            *b = tmpCalc;

            if(*b < 0)
            {
                *b = 0;
            }

            if(*b > 255)
            {
                *b = 255;
            }
        }

    }

signals:
    void checkResut();
    //void dxfCheckResult(const WrapMat);

private:
    //推理
    void InferImage(WrapMat & wrapMat);
    void getCCTAndBrightness(WrapMat & wrapMat);
    std::string CheckLeak(WrapMat & wMat,CheckLeakPara &checkLeakPara);
    void run() override;

    // std::vector<std::string> segClasses;
    // std::vector<std::string> detectionClasses;
    SegmentionInfer segInfer;
    ObjectDetectionInfer DetectionInfer;
    bool isLoadInferOK = false;
    std::list<WrapMat> listMat;
    bool hasBuffer[2] = {false, false};
    bool isFirstInit = true;
    std::vector<std::string> DectectionClasses;

};

#endif // CVALGROTHIM_H
