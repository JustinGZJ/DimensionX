#ifndef HALLABEL_H
#define HALLABEL_H

#include <QWidget>
#include <QLabel>
#include <QWheelEvent>
#include <QToolBar>
#include <HalconCpp.h>
#include <mutex>


#define USE_OPENCV_DISP
#ifdef USE_OPENCV_DISP
#include <opencv.hpp>
#include "HALKit.h"
#endif

/*


*/


//设置边框颜色
class HALLabel : public QWidget
{
   Q_OBJECT
public:
    explicit HALLabel(QWidget *parent = nullptr);

    ~HALLabel(){}
    //tools  to  as prefix to avoid function name collipse
    void toDrawRetangle1(double &r1, double &c1, double &r2, double &c2, const char * color = "green");

    void toDrawCircle(double &r, double &c, double &radius, const char * color = "green");

    void genArc();

    //disp obj
    bool dispObject(const HalconCpp::HObject & hv_Image, bool isDetach = false, bool isCopy = true);

    //read iamge
    void ReadImage(std::string ImageName);

    //get what image stored in the label
    void toHObject(HalconCpp::HObject & OutputArray);

    void FlushBuffer();

#ifdef USE_OPENCV_DISP
    //get what image stored in the label by opencv format
    std::string toMat(cv::Mat & OutputArray);
    std::string setImage(cv::Mat & InputArray);
#endif
    //set iamge
    void setImage(HalconCpp::HObject & InputArray);

    //init the window size
    void Init(float w = 400, float h = 300);

    void UpdateUI();

    void wheelEvent(QWheelEvent * ev);

    void mousePressEvent(QMouseEvent *ev);

    void mouseMoveEvent(QMouseEvent *ev);

    void mouseReleaseEvent(QMouseEvent *ev);

    void SetWindowParam(std::string para ="background_color" , std::string value = "black");
    HalconCpp::HTuple & GetHandle(){return m_hHalconID;}
    std::unique_lock<std::recursive_mutex> lockWindow(){return std::unique_lock<std::recursive_mutex>(mtx);}

signals:
    void activatedWindowIndex(int);

protected:
    void resizeEvent(QResizeEvent *event);
    void paintEvent();
    void ActivatedWindowIndex();

public:

    int HalWindowIndex = 0;
    HalconCpp::HObject m_hCurrentImg;
    HalconCpp::HObject m_hResizedImg;

    HalconCpp::HTuple m_labelID = NULL;
    HalconCpp::HTuple m_hHalconID  = NULL;
    HalconCpp::HTuple m_tMouseDownRow;
    HalconCpp::HTuple m_tMouseDownCol;
    HalconCpp::HTuple m_hvScaledRate;
    HalconCpp::HTuple m_scaledHeight, m_scaledWidth;
    HalconCpp::HTuple m_imgWidth, m_imgHeight;

    double WindowWidth = 0.0;
    double WindowHeight = 0.0;

    //鼠标按下的位置
    bool isDrawing = false;   ///if is drawing retecngle or circle or... tip user it's invalid
    bool m_bIsMove = false;
    bool m_bIsEqualScale = false;
    bool m_bIsShowCenter = false;

    QLabel *m_label = nullptr;   ///for display the postion of mouse when moved on the image
    const int WindowBoarder = 0;
    std::recursive_mutex mtx;

};

#endif // HALLABEL_H
