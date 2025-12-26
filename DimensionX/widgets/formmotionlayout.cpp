#include "pch.h"
#include "formmotionlayout.h"
#include "ui_formmotionlayout.h"
#include "formmotionpannel.h"

FormMotionLayout::FormMotionLayout(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::FormMotionLayout)
{
    ui->setupUi(this);

    gridLayout = new QGridLayout(this);
    auto CtrlPannel = new FormMotionPannel();

    gridLayout->addWidget(CtrlPannel,0,0,1,1);
    CtrlPannel->setFixedWidth(PannelWidth);




    // formDxfFile = new FormDxfFile();
    // gridLayout->addWidget(formDxfFile,0,1,1,1);

    // connect(formCtrlPannel, &FormDxfFileCtrlPannel::pushButton_load,[=](){
    //     QString fileName = QFileDialog::getOpenFileName(nullptr, tr("Load File"), "", tr("DXF Files (*.dxf);; DWG Files (*.dwg);; CXF Files (*cxf);; CWG Files (*cwg)"));
    //     [[maybe_unused]] bool res = formDxfFile->readFile(fileName.toStdString(),formDxfFile->getCurrentViewIdx());
    // });
}

FormMotionLayout::~FormMotionLayout()
{
    delete ui;
}
