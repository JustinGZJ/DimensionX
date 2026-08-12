#include "hallabel.h"
#include "halkit.h"
#include "../formhistory.h"
using namespace HalconCpp;

#define ZOOMRATIO 2.0
#pragma execution_character_set("utf-8")

HALLabel::HALLabel(QWidget *parent)
    : QWidget(parent)
{
    m_bIsMove = false;
}

void HALLabel::toDrawRetangle1(double &r1, double &c1, double &r2, double &c2,  const char * color)
{
    using namespace HalconCpp;
    r1 = 0;
    c1 = 0;
    r2 = 0;
    c2 = 0;
    HTuple R1 = 0, C1 = 0, R2 = 0, C2 = 0;
    HTuple hv_winHandle = m_hHalconID;
    HObject ROI;
    try{
        if(NULL == m_hHalconID){
            return;
        }
        else if(HALKit::isImageEmtpy(m_hCurrentImg))
        {
            WriteString(hv_winHandle, "No image found");
        }else if(isDrawing)
        {
            WriteString(hv_winHandle, "请画完上一次的搜索框 / please drawing over that previously");
            return;
        }

        SetColor(hv_winHandle, color);
        SetDraw(hv_winHandle,"margin");
        SetTposition(hv_winHandle,10,10);
        WriteString(hv_winHandle, "点击右键或者长按触摸屏幕等待十字消失确认 /click right button or touch the screen a while for sure");
        isDrawing = true;
        DrawRectangle1(hv_winHandle, &R1, &C1, &R2,&C2);
        r1 = R1[0].D();
        c1 = C1[0].D();
        r2 = R2[0].D();
        c2 = C2[0].D();
        GenRectangle1(&ROI,R1, C1, R2,C2);
        HalconCpp::DispObj(ROI, hv_winHandle);
        HalconCpp::FlushBuffer(m_hHalconID);
    }catch(HalconCpp::HException & Error)
    {
        Q_UNUSED(Error);
    }
    isDrawing = false;
}

void HALLabel::toDrawCircle(double &r, double &c, double &radius, const char * color)
{
    using namespace HalconCpp;
    r = 0;
    c = 0;
    radius = 0;
    HTuple R = 0, C = 0, Radius = 10;
    HTuple hv_winHandle = m_hHalconID;
    HObject ROI;
    try{
        if(NULL == m_hHalconID){
            return;
        }
        else if(HALKit::isImageEmtpy(m_hCurrentImg))
        {
            WriteString(hv_winHandle, "No image found");
        }else if(isDrawing)
        {
            WriteString(hv_winHandle, "请画完上一次的搜索框");
            return;
        }

        SetColor(hv_winHandle, color);
        SetDraw(hv_winHandle,"margin");
        SetTposition(hv_winHandle,10,10);
        WriteString(hv_winHandle, "点击右键或者长按触摸屏幕等待十字消失确认");
        isDrawing = true;
        DrawCircle(hv_winHandle, &R, &C, &Radius);
        r = R[0].D();
        c = C[0].D();
        radius = Radius[0].D();
        GenCircle(&ROI,R,C,Radius);
        HalconCpp::DispObj(ROI, hv_winHandle);
        HalconCpp::FlushBuffer(m_hHalconID);
    }catch(HalconCpp::HException & Error)
    {
        Q_UNUSED(Error);
    }
    isDrawing = false;
}

void HALLabel::genArc()
{
    //HalconCpp::DrawCircle()
}

void HALLabel::UpdateUI()
{
    using namespace  HalconCpp;
    try{
        if(NULL != m_hHalconID)
        {
            SetSystem("flush_graphic","false");
            DetachBackgroundFromWindow(m_hHalconID);
            AttachBackgroundToWindow(m_hCurrentImg, m_hHalconID);
            SetSystem("flush_graphic","true");
        }
    }catch(HalconCpp::HException & Error)
    {
        HalconCpp::HTuple ErrorInfo;
        Error.ToHTuple(&ErrorInfo);
        std::cout << ErrorInfo.ToString().Text()<<std::endl;
    }
}


bool HALLabel::dispObject(const HalconCpp::HObject & hv_ImageDisp, bool isDetach, bool isCopy)
{
    using namespace HalconCpp;
    using namespace cv;

    std::lock_guard<std::recursive_mutex> lck(mtx);
#if 0
    'image'
            'region'
            'xld_cont'
            'xld_poly'
            'xld_parallel'
#endif
    HTuple objType;
    try{
        GetObjClass(hv_ImageDisp, &objType);
        if (0 != (int(HTuple("region")==objType))){
            //qDebug() << "display region";
            HalconCpp::DispObj(hv_ImageDisp,m_hHalconID);
        }
        else if(0 != (int(HTuple("image")==objType))) {
            //qDebug() << "display image ";
            //rewrite by gpt
            GetImageSize(hv_ImageDisp, &m_imgWidth, &m_imgHeight);
            if(isCopy){
                m_hCurrentImg.Clear();
                CopyImage(hv_ImageDisp,&m_hCurrentImg);
            }

            // Get window size
            HTuple WinHeight = WindowHeight; // height();
            HTuple WinWidth = WindowWidth; // width();
            // Calculate image and window ratios
            double RatioImage = m_imgWidth[0].D() / m_imgHeight[0].D();
            double RatioWindow = WinWidth[0].D() / WinHeight[0].D();

            // Create or detach window
            if (m_hHalconID == NULL)
            {
                OpenWindow(0, 0, width(), height(), (long long)this->winId(), "visible", "black", &m_hHalconID);
            }
            else
            {
                if(isDetach)
                {
                    DetachBackgroundFromWindow(m_hHalconID);
                }
            }

            // Set image size in window
            if (RatioImage < RatioWindow)
            {
                double resizeWidth = m_imgHeight[0].D() * RatioWindow;
                double XBias = (m_imgWidth[0].D() - resizeWidth) / 2;
                SetPart(m_hHalconID, 0, XBias, m_imgHeight[0].D(), resizeWidth + XBias);
            }
            else
            {
                double resizeHeight = m_imgWidth[0].D() / RatioWindow;
                double YBias = (m_imgHeight[0].D() - resizeHeight) / 2;
                SetPart(m_hHalconID, YBias, 0, resizeHeight + YBias, m_imgWidth[0].D());
            }

            if(isDetach)
            {
                AttachBackgroundToWindow(hv_ImageDisp, m_hHalconID);
            }else
            {
                HalconCpp::DispObj(hv_ImageDisp,m_hHalconID);
                HalconCpp::SetDraw(m_hHalconID,"margin");
            }

        }
        else
        {
            return false;
        }
    }catch(HalconCpp::HException & e)
    {
        (void)e;
    }
    return true;
}


void HALLabel::ReadImage(std::string ImageName)
{
    try {
        HalconCpp::ReadImage(&m_hCurrentImg, ImageName.c_str());
        dispObject(m_hCurrentImg, false, false);
        FlushBuffer();
    } catch (HalconCpp::HException e) {
        HalconCpp::HTuple error;
        e.ToHTuple(&error);
        FormHistory::Ins()->addInfo(QObject::tr("load image failed: ") + QString::fromLocal8Bit(error.ToString().Text()));
    }
}

void HALLabel::toHObject(HalconCpp::HObject & OutputArray)
{
    try {
        HalconCpp::CopyImage(m_hCurrentImg, &OutputArray);
    } catch (HalconCpp::HException e) {
        Q_UNUSED(e);
    }
}


void HALLabel::FlushBuffer(){
    std::lock_guard<std::recursive_mutex> lck(mtx);
    try {
        HalconCpp::FlushBuffer(m_hHalconID);
    } catch (HalconCpp::HException e) {
        Q_UNUSED(e);
    }
}


//to opencv
std::string HALLabel::toMat(cv::Mat & OutputArray){
    if(HALKit::isImageEmtpy(m_hCurrentImg))
    {
        return "Image is Empty";
    }
    try{
        HALKit::HObject2Mat(m_hCurrentImg, OutputArray);
        return "OK";
    }
    catch(std::exception & e)
    {
        return e.what();
    }
}

//reset the image
void HALLabel::setImage(HalconCpp::HObject & InputArray)
{
    if(HALKit::isImageEmtpy(InputArray))
    {
        return;
    }
    m_hCurrentImg = InputArray;
}

std::string HALLabel::setImage(cv::Mat & InputArray)
{
    if(InputArray.empty())
    {
        return "Image is Empty";
    }
    try{
        HALKit::MatToHObj(InputArray,m_hCurrentImg) ;
        return "OK";
    }catch(std::exception & e)
    {
        return e.what();
    }

}

void HALLabel::Init(float w, float h)
{
    try{
        WindowHeight = h;
        WindowWidth = w;
        HalconCpp::SetWindowAttr("border_width",0);
#if 1
        HalconCpp::OpenWindow(WindowBoarder,WindowBoarder, width()-2*WindowBoarder, height()-2*WindowBoarder, (long long)this->winId(), "visible", "black", &m_hHalconID);
        HalconCpp::SetWindowParam(m_hHalconID, "flush", "false");
#else
        HalconCpp::OpenWindow(WindowBoarder,WindowBoarder, width()-2*WindowBoarder, height()-2*WindowBoarder, (long long)this->winId(), "buffer", "black", &m_hHalconID);
        HalconCpp::SetWindowParam(m_hHalconID, "flush", "false");
#endif
        HalconCpp::SetDraw(m_hHalconID,"margin");
    }
    catch(HalconCpp::HException & Error)
    {
        HalconCpp::HTuple ErrorInfo;
        Error.ToHTuple(&ErrorInfo);
        std::cout << ErrorInfo.ToString().Text()<<std::endl;
    }
}

//鼠标滚轮缩放事件，用于缩放图像
void HALLabel::wheelEvent(QWheelEvent *ev)
{
    ActivatedWindowIndex();
    double Zoom;
    HTuple  mouseRow, mouseCol, Button;
    HTuple startRowBf, startColBf, endRowBf, endColBf, Ht, Wt, startRowAft, startColAft, endRowAft, endColAft;
    //滚轮前滑，放大
    if (ev->angleDelta().y() > 0)
    {
        Zoom = ZOOMRATIO;
    }
    else
    {
        Zoom = 1 / ZOOMRATIO;
    }

    try{
        SetCheck("~give_error");
        GetMposition(m_hHalconID, &mouseRow, &mouseCol, &Button);
        SetCheck("give_error");
        GetPart(m_hHalconID, &startRowBf, &startColBf, &endRowBf, &endColBf);
        Ht = endRowBf - startRowBf;
        Wt = endColBf - startColBf;
        if ((Ht * Wt < 20000 * 20000 || Zoom == ZOOMRATIO))
        {
            startRowAft = mouseRow - ((mouseRow - startRowBf) / Zoom);
            startColAft = mouseCol - ((mouseCol - startColBf) / Zoom);
            endRowAft = startRowAft + (Ht / Zoom);
            endColAft = startColAft + (Wt / Zoom);
            if (endRowAft - startRowAft < 2)
            {
                return;
            }

            if (m_hHalconID != NULL)
            {
                DetachBackgroundFromWindow(m_hHalconID);
            }
            SetPart(m_hHalconID, startRowAft, startColAft, endRowAft, endColAft);
            AttachBackgroundToWindow(m_hCurrentImg, m_hHalconID);
        }
        FlushBuffer();
    }catch(HalconCpp::HException & Error)
    {
        Q_UNUSED(Error);
    }
}

//鼠标按下事件，中间脱图片，左键可能是绘制，右键确定,所以左右键是有用的
void HALLabel::mousePressEvent(QMouseEvent *ev)
{
    try{
        switch(ev->button())
        {
        case Qt::LeftButton:
            ActivatedWindowIndex();
            break;
        case Qt::MiddleButton:
            ActivatedWindowIndex();
            HTuple mouseRow, mouseCol, Button;
            SetCheck("~give_error");
            GetMposition(m_hHalconID, &mouseRow, &mouseCol, &Button);
            SetCheck("give_error");
            //鼠标按下时的行列坐标
            m_tMouseDownRow = mouseRow;
            m_tMouseDownCol = mouseCol;
            m_bIsMove = true;
            break;
        }
    }catch(HalconCpp::HException & Error)
    {
        HalconCpp::HTuple ErrorInfo;
        Error.ToHTuple(&ErrorInfo);
        std::cout << ErrorInfo.ToString().Text()<<std::endl;
    }
}

void HALLabel::mouseReleaseEvent(QMouseEvent *ev)
{
    //any way if button released, moving picture is forbidden
    switch (ev->button()) {
    case Qt::MiddleButton:
        m_bIsMove = false;
        break;
    default:
        m_bIsMove = false;
        break;
    }
}

//鼠标移动事件
void HALLabel::mouseMoveEvent(QMouseEvent *ev)
{
    try{
        HTuple startRowBf, startColBf, endRowBf, endColBf, mouseRow, mouseCol, Button;
        //获取当前鼠标在原图的位置
        SetCheck("~give_error");
        GetMposition(m_hHalconID, &mouseRow, &mouseCol, &Button);
        SetCheck("give_error");
        //鼠标按下并移动时，移动图像，否则只显示坐标
        if (m_bIsMove)
        {
            //计算移动值
            double RowMove = mouseRow[0].D() - m_tMouseDownRow[0].D();
            double ColMove = mouseCol[0].D() - m_tMouseDownCol[0].D();

            //得到当前的窗口坐标
            GetPart(m_hHalconID, &startRowBf, &startColBf, &endRowBf, &endColBf);

            //移动图像
            if (m_hHalconID != NULL)
            {
                //如果有图像，则先清空图像
                DetachBackgroundFromWindow(m_hHalconID);
            }
            SetPart(m_hHalconID, startRowBf - RowMove, startColBf - ColMove, endRowBf - RowMove, endColBf - ColMove);
            AttachBackgroundToWindow(m_hCurrentImg, m_hHalconID);
        }

        //获取灰度值
        HTuple pointGray;
        SetCheck("~give_error");
        GetGrayval(m_hCurrentImg, mouseRow, mouseCol, &pointGray);
        SetCheck("give_error");
        FlushBuffer();
        //设置坐标
        if(nullptr != m_label){
            m_label->setText(QString("X坐标：%1    Y坐标：%2    灰度值：%3").arg(mouseCol[0].D()).arg(mouseRow[0].D()).arg(pointGray[0].D()));
        }
    }catch(HalconCpp::HException & Error)
    {
        Q_UNUSED(Error);

    }
    Q_UNUSED(ev);
}

void HALLabel::resizeEvent(QResizeEvent *event){
    QWidget::resizeEvent(event);
    try{
        HalconCpp::SetWindowExtents(m_hHalconID,WindowBoarder,WindowBoarder,width()-2*WindowBoarder,height()-2*WindowBoarder);
        FlushBuffer();
    }catch(HalconCpp::HException & Error)
    {
        (void)Error;
    }
}

void HALLabel::SetWindowParam(std::string para, std::string value )
{
    try{
    HalconCpp::SetWindowParam(m_hHalconID, para.c_str(), value.c_str());
    }catch(HalconCpp::HException & e)
    {
        (void)e;
    }
}

void HALLabel::ActivatedWindowIndex()
{
    // SetWindowParam("background_color", "green");
    emit activatedWindowIndex(HalWindowIndex);
}
