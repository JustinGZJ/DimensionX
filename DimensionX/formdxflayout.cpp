/*
 * @Author: CraneSun sk602015817@hotmail.com
 */
#include "formdxflayout.h"
#include "ui_formdxflayout.h"
#include "../WidgetCAD/widgetcad.h"
#include "../SerialPortEx/SerialPortEx/formserialport.h"


FormdxfLayout::FormdxfLayout(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::FormdxfLayout)
{
    ui->setupUi(this);


    gridLayout = new QGridLayout(this);
#if 0
    formCtrlPannel = new FormDxfFileCtrlPannel();
    gridLayout->addWidget(formCtrlPannel,0,0,1,1);
    formCtrlPannel->setFixedWidth(350);
#endif
    formDxfFile = new FormDxfFile();
    gridLayout->addWidget(formDxfFile,0,0,1,1);

#if 0
    connect(formCtrlPannel, &FormDxfFileCtrlPannel::pushButton_load,[=](){
        //QString fileName = QFileDialog::getOpenFileName(nullptr, tr("Load File"), "", tr("DXF Files (*.dxf);; DWG Files (*.dwg);; CXF Files (*cxf);; CWG Files (*cwg)"));
        QString fileName = QFileDialog::getOpenFileName(nullptr, tr("Load File"), "", tr("DXF Files (*.dxf *dwg *cwg)"));
        //QString fileName = QFileDialog::getOpenFileName(nullptr, tr("Load File"), "", tr("Images (*.png *.jpg *.bmp)"));
        [[maybe_unused]] bool res = formDxfFile->readFile(fileName.toStdString(),formDxfFile->getCurrentViewIdx());
    });


    connect(formCtrlPannel, &FormDxfFileCtrlPannel::sort,[=](int align, int method){
        auto idx = formDxfFile->getCurrentViewIdx();
        formDxfFile->ShowCAD(idx);
        formDxfFile->SortItemPath(idx);
        formDxfFile->ShowPath(idx);
        formDxfFile->FitView(idx);
    });
#endif
}

FormdxfLayout::~FormdxfLayout()
{
    delete ui;
}


