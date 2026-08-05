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
    
    // 根据当前状态设置按钮显示
    switch(isSaveImage){
    case 0:
        ui->pushButton_SaveImage->setStyleSheet("background-color: #FE6599; color: white;");
        ui->pushButton_SaveImage->setText("不保存图片\nNo Save");
        break;
    case 1:
        ui->pushButton_SaveImage->setStyleSheet("background-color: #FF9933; color: white;");
        ui->pushButton_SaveImage->setText("保存NG图片\nSave NG");
        break;
    case 2:
        ui->pushButton_SaveImage->setStyleSheet("background-color: #65FE99; color: white;");
        ui->pushButton_SaveImage->setText("保存所有图片\nSave All");
        break;
    }
}

FormCameraPannel::~FormCameraPannel()
{
    delete ui;
}

void FormCameraPannel::on_pushButton_LoadImage_clicked()
{
    QString fileName = QFileDialog::getOpenFileName(this, tr("Load File"), "", tr("Images (*.png *.jpg *.jpeg *.bmp)"));
    if(fileName.isEmpty()){
        return;
    }
    emit loadImage(fileName);
}


void FormCameraPannel::on_pushButton_LoadDir_clicked()
{
    QString dirName = QFileDialog::getExistingDirectory(nullptr, tr("Load Image Directory"), "");
    if(dirName.isEmpty()){
        return;
    }
    emit batchTestImages(dirName);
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
    // 三态循环：0 -> 1 -> 2 -> 0
    isSaveImage = (isSaveImage + 1) % 3;
    
    switch(isSaveImage){
    case 0:
        // 不保存 - 红色
        ui->pushButton_SaveImage->setStyleSheet("background-color: #FE6599; color: white;");
        ui->pushButton_SaveImage->setText("不保存图片\nNo Save");
        break;
    case 1:
        // 仅保存NG - 橙色
        ui->pushButton_SaveImage->setStyleSheet("background-color: #FF9933; color: white;");
        ui->pushButton_SaveImage->setText("保存NG图片\nSave NG");
        break;
    case 2:
        // 保存所有 - 绿色
        ui->pushButton_SaveImage->setStyleSheet("background-color: #65FE99; color: white;");
        ui->pushButton_SaveImage->setText("保存所有图片\nSave All");
        break;
    }
}

