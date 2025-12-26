#include "pch.h"
#include "forminspectcam.h"
#include "ui_forminspectcam.h"
#include "hallabel.h"
#include <camera.h>

FormInspectCam::FormInspectCam(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::FormInspectCam)
{
    ui->setupUi(this);
    ui->pushButton->setVisible(false);

    const int MotionHeight = 300;
    const int OperationHeight = 64;


    ui->widget_motion->setFixedHeight(MotionHeight);
    ui->widget_cam_operation->setFixedHeight(OperationHeight);



    static auto halLabel = new HALLabel(ui->widget_layout_cam);

    halLabel->resize(640,480);
    halLabel->Init(640,480);

    try{
        cv::Mat Image;
        std::cout <<"start grab\n";
        Camera::Ins()->GrabImage(Image,0);
        std::cout <<"end grab\n";
        HalconCpp::HObject hObj;
        HALKit::MatToHObj(Image,hObj);
        halLabel->dispObject(hObj);

    }catch(std::exception & e){
        qDebug() << e.what();
    }

    QToolBar * tools = new QToolBar("Tools",ui->widget_cam_operation);

    {
        QPushButton * button = new QPushButton("line");
        connect(button,&QPushButton::clicked,[=](){

        });
        tools->addWidget(button);
    }

    {
        QPushButton * button = new QPushButton("circle");
        connect(button,&QPushButton::clicked,[=](){

        });
        tools->addWidget(button);
    }

}

FormInspectCam::~FormInspectCam()
{
    delete ui;
}

void FormInspectCam::on_pushButton_clicked()
{

}

