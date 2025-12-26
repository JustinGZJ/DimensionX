#include "pch.h"
#include "machine.h"
#include "cvalgrothim.h"

#include "Style.h"
#include "dialogsettingcheckleak.h"
#include "ui_dialogsettingcheckleak.h"
//注意这个默认是要检测的

DialogSettingCheckLeak::DialogSettingCheckLeak(int _MapIdx, QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::DialogSettingCheckLeak)
{
    ui->setupUi(this);

    MapIdx = _MapIdx;
    CHECK_INDEX(MapIdx);
    m_halLabel = new HALLabel(ui->widget);
    auto geo = ui->widget->geometry();
    m_halLabel->resize(geo.width(),geo.height());
    m_halLabel->Init(geo.width(),geo.height());

    QString Title = "通道"+QString::number(MapIdx+1)+" 设置漏光参数 ";
    Title = Title + "Channel "+QString::number(MapIdx+1)+" to setting leak check parameter ";
    setWindowTitle(Title);
    if(0 == GetSettingI(KEY_ISCHECKLEAK(MapIdx)))
    {
        ui->pushButton_EnableCheck->setStyleSheet("background-color: #65FE99");
    }
    else
    {
        ui->pushButton_EnableCheck->setStyleSheet("background-color: #FE6599");
    }

    auto val = GetSettingS(KEY_LEAK_CIRCLE_THRES(MapIdx));
    ui->lineEdit_ThresHold->setText(val);

    val = GetSettingS(KEY_LEDBIAS(MapIdx));
    ui->lineEdit_EccentricityDis->setText(val);

    val = GetSettingS(KEY_LEAKAREA_THRES(MapIdx));
    ui->lineEdit_MinLeakedArea->setText(val);

    int CCT_LOWER = GetSettingI(KEY_CCT_LOWER(MapIdx));
    int CCT_UPPER = GetSettingI(KEY_CCT_UPPER(MapIdx));

    int V_LOWER = GetSettingI(KEY_V_LOWER(MapIdx));
    int V_UPPER = GetSettingI(KEY_V_UPPER(MapIdx));

    ui->lineEdit_CCT_Lower->setText(QString::number(CCT_LOWER));
    ui->lineEdit_CCT_Upper->setText(QString::number(CCT_UPPER));

    ui->lineEdit_V_Lower->setText(QString::number(V_LOWER));
    ui->lineEdit_V_Upper->setText(QString::number(V_UPPER));

#ifndef CHECK_CCT
    ui->lineEdit_CCT_Lower->setVisible(false);
    ui->lineEdit_CCT_Upper->setVisible(false);
    ui->label_CCTH->setVisible(false);
    ui->label_CCTL->setVisible(false);
#endif
}

DialogSettingCheckLeak::~DialogSettingCheckLeak()
{
    delete ui;
    delete m_halLabel;
}

void DialogSettingCheckLeak::on_pushButton_ApplyParameter_clicked()
{
    //二值化不可能小于1 大于255
    double val = ui->lineEdit_ThresHold->text().toDouble();
    if(val < 1)
    {
        val = 1;
        ui->lineEdit_ThresHold->setText("1");
    }else if(val > 255)
    {
        val=255;
        ui->lineEdit_ThresHold->setText("255");
    }
    SetSettingS(KEY_LEAK_CIRCLE_THRES(MapIdx),QString::number(val));

    //检测偏心距离
    val = ui->lineEdit_EccentricityDis->text().toDouble();
    if(val < 1)
    {
        val = 1;
        ui->lineEdit_EccentricityDis->setText("1");
    }
    SetSettingS(KEY_LEDBIAS(MapIdx),QString::number(val));

    //检测漏光
    val = ui->lineEdit_MinLeakedArea->text().toDouble();
    if(val < 1)
    {
        val = 1;
        ui->lineEdit_MinLeakedArea->setText("1");
    }
    SetSettingS(KEY_LEAKAREA_THRES(MapIdx),QString::number(val));

#ifdef CHECK_CCT
    int CCTLower = ui->lineEdit_CCT_Lower->text().toInt();
    int CCTUpper = ui->lineEdit_CCT_Upper->text().toInt();
    SetValueS(KEY_CCT_LOWER(MapIdx), QString::number(CCTLower));
    SetValueS(KEY_CCT_UPPER(MapIdx), QString::number(CCTUpper));
#endif

    int VLower = ui->lineEdit_V_Lower->text().toInt();
    int VUpper = ui->lineEdit_V_Upper->text().toInt();

    SetSettingS(KEY_V_LOWER(MapIdx), QString::number(VLower));
    SetSettingS(KEY_V_UPPER(MapIdx), QString::number(VUpper));
    MSerials::SaveSettingData();
}


void DialogSettingCheckLeak::on_pushButton_EnableCheck_clicked()
{
    if(0 != GetSettingI(KEY_ISCHECKLEAK(MapIdx)))
    {
        SetSettingS(KEY_ISCHECKLEAK(MapIdx),"0");
    }
    else
    {
        SetSettingS(KEY_ISCHECKLEAK(MapIdx),"1");
    }
    if(0 == GetSettingI(KEY_ISCHECKLEAK(MapIdx)))
    {
        ui->pushButton_EnableCheck->setStyleSheet("background-color: #65FE99");
    }
    else
    {
        ui->pushButton_EnableCheck->setStyleSheet("background-color: #FE6599");
    }
    MSerials::SaveSettingData();
}


void DialogSettingCheckLeak::on_pushButton_LoadImage_clicked()
{
    using namespace MSerials;
    if(nullptr == m_halLabel) return;
    {
        using namespace HalconCpp;
        QStringList fileNames = QFileDialog::getOpenFileNames(this, tr("Open Image Files"), ".", tr("Image Files (*.jpg *.bmp *.png)"));
        //qDebug() << fileNames;
        for( auto & name : fileNames)
        {
            try{
                std::string ImageName = name.toStdString();
                m_halLabel->ReadImage(ImageName.c_str());
                break;
            }catch(HalconCpp::HException & e)
            {
                Q_UNUSED(e);
            }
        }
    }
}


void DialogSettingCheckLeak::on_pushButton_Test_clicked()
{
    auto CurrentWindowIndex = MapIdx;
    if(isValidMapIdx(CurrentWindowIndex)){
        WrapMat wMat;
        wMat.CameraIndex = MapIdx;
        wMat.SnapIndex = -1;
        try{
            m_halLabel->toMat(wMat.Image);
            if(wMat.Image.empty()){
                return;
            }
            CvAlgrothim::Ins()->DispImage(wMat, m_halLabel);
            auto StartTick = clock();
            CvAlgrothim::Ins()->runCheck(wMat,m_halLabel->GetHandle());
            wMat.costTime = clock()-StartTick;
            CvAlgrothim::Ins()->DispResult(wMat, m_halLabel, true);
            m_halLabel->FlushBuffer();
        }catch(cv::Exception & e){
            (void)e;
        }
    }
}

