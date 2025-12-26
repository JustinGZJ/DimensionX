#include <pch.h>
#include "formcameralayout.h"
#include "formcamerapannel.h"
#include "formcameradisplay.h"
#include "ui_formcameralayout.h"
#include "camera.h"
#include "hallabel.h"
#include "machine.h"
#include "cvalgrothim.h"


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
