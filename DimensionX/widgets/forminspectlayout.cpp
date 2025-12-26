#include "pch.h"
#include "forminspectlayout.h"
#include "ui_forminspectlayout.h"
#include "forminspecteditarea.h"
#include "forminspectcam.h"



FormInspectLayout::FormInspectLayout(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::FormInspectLayout)
{
    ui->setupUi(this);
    layout = new QGridLayout(this);
    //4 area
    //

    auto editArea = new FormInspectEditArea();
    layout->addWidget(editArea,0,0,1,1);


    auto camAera = new FormInspectCam();
    layout->addWidget(camAera,0,1,1,1);
    camAera->setFixedWidth(640);

}

FormInspectLayout::~FormInspectLayout()
{
    delete ui;
}

