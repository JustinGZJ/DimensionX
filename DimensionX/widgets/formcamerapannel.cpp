#include "formcamerapannel.h"
#include "ui_formcamerapannel.h"
#include <QVBoxLayout>
#include <QGridLayout>
#include "../dialogvalidpassword.h"

extern int isSaveImage;
FormCameraPannel::FormCameraPannel(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::FormCameraPannel)
{
    ui->setupUi(this);
    if(isSaveImage){
        ui->pushButton_SaveImage->setStyleSheet("background-color: #65FE99");
    }
    else
    {
        ui->pushButton_SaveImage->setStyleSheet("background-color: #FE6599");
    }
}

FormCameraPannel::~FormCameraPannel()
{
    delete ui;
}

void FormCameraPannel::on_pushButton_LoadImage_clicked()
{
    QString fileName = QFileDialog::getOpenFileName(nullptr, tr("Load File"), "", tr("Images (*.png *.jpg *.bmp)"));
    emit loadImage(fileName);
}


void FormCameraPannel::on_pushButton_Snap_clicked()
{
    emit snapImage();
}


void FormCameraPannel::on_pushButton_Test_clicked()
{
    emit testImage();
}


void FormCameraPannel::on_pushButton_DrawROI_clicked()
{
    {
        QString PassWord;
        DialogValidPassWord dlg(&PassWord);
        dlg.setModal(true);
        dlg.show();
        dlg.exec();
        if("778899" != PassWord){
            return;
        }
    }
    emit drawROI();
}


void FormCameraPannel::on_pushButton_SaveImage_clicked()
{
    isSaveImage = !isSaveImage;
    if(isSaveImage){
        ui->pushButton_SaveImage->setStyleSheet("background-color: #65FE99");
    }
    else
    {
        ui->pushButton_SaveImage->setStyleSheet("background-color: #FE6599");
    }
}

