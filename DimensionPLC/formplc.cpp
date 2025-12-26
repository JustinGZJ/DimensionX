#include "formplc.h"
#include "ui_formplc.h"
#include <QRegularExpression>
#ifdef _WIN32
#include "Windows.h"
#endif

#include "../third_party/MSerialsPLC/MSerialsPLC.h"


FormPLC::FormPLC(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::FormPLC)
{
    ui->setupUi(this);
    ui->comboBox_Protocal->addItem(tr("MC ASCII"));
    ui->comboBox_Protocal->addItem(tr("Modbus TCP"));
    ui->pushButton_Connect->setStyleSheet("background-color:red;");

    connect(&threadPLC, &ThreadPLC::dataReady,[=](QVector<unsigned short> Data, int AddStart, const char* Area){
       emit dataReady(Data,AddStart, Area);
    });
    connect(&threadPLC, &ThreadPLC::connectState,[=](bool isOn){
        if(isOn){
            ui->pushButton_Connect->setStyleSheet("background-color:green;");
        }
        else
        {
            ui->pushButton_Connect->setStyleSheet("background-color:red;");
        }
    });
}


void FormPLC::Init(QString Ip, int _host, int CoreAffinity)
{
    if(Kit::isIPValid(Ip)){
        ui->lineEdit_IP->setText(Ip);
        threadPLC.setPLCIP(Ip);
    }
    host = _host;

    threadPLC.setPriority(QThread::Priority::TimeCriticalPriority);
    threadPLC.start();
    threadPLC.CoreAffinity = CoreAffinity;
    if(CoreAffinity > -1){
        auto  handle = threadPLC.currentThreadId();
        ::SetThreadAffinityMask(handle, CoreAffinity);//绑定线程与cpu核
    }
    qDebug() << "binding core ing...";
}

FormPLC::~FormPLC()
{
    delete ui;
}

void FormPLC::on_pushButton_Connect_clicked()
{
    if(Kit::isIPValid(ui->lineEdit_IP->text())){
        if(threadPLC.getIP() != ui->lineEdit_IP->text())
        {
            threadPLC.setPLCIP(ui->lineEdit_IP->text());
            threadPLC.ToPLCPushBack(CmdPLC(PLC_DISCONNECT));
            emit changeIp(threadPLC.getIP());
        }
    }
}

void FormPLC::WriteData(QString Area , QByteArray Data, int AddressStart, int DataLength )
{

}

QByteArray FormPLC::ReadData(QString Area, int AddressStart, int DataLength)
{

    return QByteArray();
}

void FormPLC::on_pushButton_WriteData_clicked()
{

}

