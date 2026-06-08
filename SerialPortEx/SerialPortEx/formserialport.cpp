#include "formserialport.h"
#include "ui_formserialport.h"
#include <QDebug>


#if 0

SerialsPort::SerialsPort()
{
    serialPort = std::make_shared<QSerialPort>();
    connect(serialPort.get(),&QSerialPort::readyRead,[=](){
        if(Buffer.size() < BufferLen){
            Buffer += serialPort->readAll();
        }
        clk_recv = clock();
        emit Notify();
    });
}


bool SerialsPort::Open(QString Com,
                       QSerialPort::BaudRate Baud,
                       QSerialPort::Parity Parity,
                       QSerialPort::DataBits Databit,
                       QSerialPort::StopBits StopBit)
{
    serialPort->setPortName(Com);
    serialPort->setBaudRate(Baud);
    serialPort->setParity(Parity);
    serialPort->setDataBits(Databit);
    serialPort->setStopBits(StopBit);
    serialPort->setFlowControl(QSerialPort::NoFlowControl);
    isPortOpened = serialPort->open(QIODevice::ReadWrite);
    return isOpened();
}


bool SerialsPort::Open(QString Com,int Baud, int Parity, int Databit, int StopBit)
{
    serialPort->setPortName(Com);
    serialPort->setBaudRate((QSerialPort::BaudRate)Baud);
    serialPort->setParity((QSerialPort::Parity)Parity);
    serialPort->setDataBits((QSerialPort::DataBits)Databit);
    serialPort->setStopBits((QSerialPort::StopBits)StopBit);
    serialPort->setFlowControl(QSerialPort::NoFlowControl);
    isPortOpened = serialPort->open(QIODevice::ReadWrite);
    return isOpened();
}

// void SerialsPort::Notify()
// {
//     if(Buffer.size() < BufferLen){
//         Buffer += serialPort->readAll();
//     }
//     clk_recv = clock();
//     emit MessageNotify();
// }

void SerialsPort::Close(){
    isPortOpened = false;
    serialPort.get()->close();
}


void SerialsPort::Write(QByteArray Bytes){
    if(!isPortOpened){
        return;
    }
    clk_send = clock();
    serialPort.get()->write(Bytes);
}

bool SerialsPort::isOpened(){return isPortOpened;}
QByteArray & SerialsPort::GetBuffer(){return Buffer;}
void SerialsPort::ClearBuffer(){ Buffer.clear(); }

#endif


bool isHexValid(QString str)
{
    for(auto & ch : str)
    {
        if(!(((ch <= '9') && (ch >= '0')) || ((ch >= 'A') && (ch <= 'F'))))
        {
            return false;
        }
    }
    return true;
}


FormSerialPort::FormSerialPort(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::FormSerialPort)
{
    ui->setupUi(this);

    serialPort = std::make_shared<QSerialPort>();
    QObject::connect(serialPort.get(),&QSerialPort::readyRead,[=](){
        if(Buffer.size() < BufferLen){
            Buffer += serialPort->readAll();
        }
        clk_recv = clock();
        emit Notify();
    });


    BUniMap[Baund1200] = QSerialPort::Baud1200;
    BUniMap[Baund2400] = QSerialPort::Baud2400;
    BUniMap[Baund4800] = QSerialPort::Baud4800;
    BUniMap[Baund9600] = QSerialPort::Baud9600;
    BUniMap[Baund19200] = QSerialPort::Baud19200;
    BUniMap[Baund38400] = QSerialPort::Baud38400;
    BUniMap[Baund57600] = QSerialPort::Baud57600;
    BUniMap[Baund115200] = QSerialPort::Baud115200;
    PUniMap[PARNONE] = QSerialPort::NoParity;
    PUniMap[PARODD] = QSerialPort::OddParity;
    PUniMap[PAREVEN] = QSerialPort::EvenParity;
    DUniMap[DATA7] = QSerialPort::Data7;
    DUniMap[DATA8] = QSerialPort::Data8;
    SUniMap[STOP1] = QSerialPort::OneStop;
    SUniMap[STOP1D5] = QSerialPort::OneAndHalfStop;
    SUniMap[STOP2] = QSerialPort::TwoStop;

    BUniIdx[Baund1200] = 0;
    BUniIdx[Baund2400] = 1;
    BUniIdx[Baund4800] = 2;
    BUniIdx[Baund9600] = 3;
    BUniIdx[Baund19200] = 4;
    BUniIdx[Baund38400] = 5;
    BUniIdx[Baund57600] = 6;
    BUniIdx[Baund115200] = 7;
    PUniIdx[PARNONE] = 0;
    PUniIdx[PARODD] = 1;
    PUniIdx[PAREVEN] = 2;
    DUniIdx[DATA7] = 0;
    DUniIdx[DATA8] = 1;
    SUniIdx[STOP1] = 0;
    SUniIdx[STOP1D5] = 1;
    SUniIdx[STOP2] = 2;


    QStringList List;
    List.clear();
    List << Baund1200 << Baund2400 << Baund4800 <<Baund9600  << Baund19200 << Baund38400  << Baund57600  << Baund115200 ;
    ui->comboBox_BAUND->addItems(List);

    List.clear();
    List <<DATA7 << DATA8;
    ui->comboBox_DATA->addItems(List);

    List.clear();
    List <<PARNONE <<PARODD <<PAREVEN;
    ui->comboBox_PARITY->addItems(List);

    List.clear();
    List <<STOP1  << STOP1D5  <<STOP2;
    ui->comboBox_STOP->addItems(List);

    listPort();

    connect(ui->comboBox_COM,&QComboBox::currentTextChanged,[=](QString Str){
        emit changeCom();
    });

    connect(ui->comboBox_BAUND,&QComboBox::currentTextChanged,[=](QString Str){
        emit changeBaud();
    });

    connect(ui->comboBox_DATA,&QComboBox::currentTextChanged,[=](QString Str){
        emit changeData();
    });

    connect(ui->comboBox_PARITY,&QComboBox::currentTextChanged,[=](QString Str){
        emit changeParity();
    });

    connect(ui->comboBox_STOP,&QComboBox::currentTextChanged,[=](QString Str){
        emit changeStop();
    });

    ui->comboBox_BAUND->setCurrentIndex(3);
    ui->comboBox_DATA->setCurrentIndex(1);
    ui->comboBox_PARITY->setCurrentIndex(0);
    ui->comboBox_STOP->setCurrentIndex(0);
    if(ui->comboBox_COM->count() > 0){
        ui->comboBox_COM->setCurrentIndex(0);
    }
    setDefaultPara(currentCom(),currentBaud(),currentParity(), currentData(), currentStop(), false);
    ui->pushButton_StartSerials->setText(tr("closed"));
    ui->label_Content->setWordWrap(true);
    ui->label_Content->setTextInteractionFlags(Qt::TextSelectableByMouse);
    setContent(tr("offline\n..."));
}

void FormSerialPort::setTitle(QString title)
{
    ui->groupBox_Name->setTitle(title);
}

void FormSerialPort::setContent(QString content)
{
    contentText = content;
    refreshContent();
}

void FormSerialPort::refreshContent()
{
    QString text = contentText;
    if(!lastTxText.isEmpty()){
        if(!text.isEmpty()){
            text += "\n";
        }
        text += lastTxText;
    }
    ui->label_Content->setText(text);
    ui->label_Content->setToolTip(lastTxFullText);
}

QStringList FormSerialPort::listPort(){
    QStringList List;
    QList<QSerialPortInfo> Infos = QSerialPortInfo::availablePorts();
    ui->comboBox_COM->clear();
    for(auto PortInfo : Infos)
    {
        List << PortInfo.portName();
    }
    ui->comboBox_COM->addItems(List);
    return List;
}

QString FormSerialPort::currentCom(){
    return ui->comboBox_COM->currentText();
}

QString FormSerialPort::currentBaud(){
    return ui->comboBox_BAUND->currentText();
}

QString FormSerialPort::currentData(){
    return ui->comboBox_DATA->currentText();
}

QString FormSerialPort::currentParity(){
    return ui->comboBox_PARITY->currentText();
}

QString FormSerialPort::currentStop(){
    return ui->comboBox_STOP->currentText();
}

bool FormSerialPort::setDefaultPara(QString com, QString baud, QString parity,
                                    QString databit, QString stopbit, bool toOpen)
{
    bool isOpen = false;
    ui->comboBox_BAUND->setCurrentIndex(BUniIdx[baud]);
    ui->comboBox_PARITY->setCurrentIndex(PUniIdx[parity]);
    ui->comboBox_DATA->setCurrentIndex(DUniIdx[databit]);
    ui->comboBox_STOP->setCurrentIndex(SUniIdx[stopbit]);
    if(toOpen){
        for(int idx=0; idx<ui->comboBox_COM->count(); idx++){
            QString itemName = ui->comboBox_COM->itemText(idx);
            if(com == itemName){
                ui->comboBox_COM->setCurrentIndex(idx);
                break;
            }
           // QString itemCode = pComboBoxA->itemData(idx, Qt::UserRole).toString();
            // do other things
        }

        serialPort.get()->setPortName(com);
        serialPort.get()->setBaudRate((QSerialPort::BaudRate)BUniMap[baud]);
        serialPort.get()->setParity((QSerialPort::Parity)PUniMap[parity]);
        serialPort.get()->setDataBits((QSerialPort::DataBits)DUniMap[databit]);
        serialPort.get()->setStopBits((QSerialPort::StopBits)SUniMap[stopbit]);
        serialPort.get()->setFlowControl(QSerialPort::NoFlowControl);
        isPortOpened = serialPort.get()->open(QIODevice::ReadWrite);
        if(isPortOpened){
            ui->pushButton_StartSerials->setText(tr("opened"));
        }
        else
        {
            ui->pushButton_StartSerials->setText(tr("closed"));
        }
        emit connectState(isPortOpened);
    }
    return isOpen;
}


FormSerialPort::~FormSerialPort()
{
    delete ui;
}

unsigned short FormSerialPort::CrcModbus16(unsigned char* data_value, unsigned char data_length)
{
    int i;
    unsigned short crc_value = 0xffff;
    while (data_length--)
    {
        crc_value ^= *data_value++;
        for (i = 0; i < 8; i++)
        {
            if (crc_value & 0x0001)
                crc_value = (crc_value >> 1) ^ 0xA001;
            else
                crc_value = crc_value >> 1;
        }
    }
    return(crc_value);
}


void FormSerialPort::on_pushButton_StartSerials_clicked()
{
    if(isOpened()){
        serialPort.get()->close();
        isPortOpened = false;
        ui->pushButton_StartSerials->setText(tr("closed"));
    }
    else{
        setDefaultPara(currentCom(),currentBaud(),currentParity(), currentData(), currentStop(), true);
    }

}

qint64 FormSerialPort::Write(QByteArray Bytes)
{
    clk_send = clock();
    const QString hex = QString::fromLatin1(Bytes.toHex(' ').toUpper());
    lastTxFullText = "TX: " + hex;
    lastTxText = lastTxFullText;
    if(hex.length() > 32){
        lastTxText = "TX: " + hex.left(23) + " ... " + hex.right(8);
    }
    qDebug() << "Serial TX" << currentCom() << lastTxFullText;
    refreshContent();
    return serialPort.get()->write(Bytes);
}

QByteArray & FormSerialPort::GetBuffer()
{
    return Buffer;
}

clock_t FormSerialPort::getLastRecvClock()
{
    return clk_recv;
}

void FormSerialPort::ClearBuffer()
{
    Buffer.clear();
}

bool FormSerialPort::isOpened()
{
    return isPortOpened;
}

bool FormSerialPort::isTimeout()
{
    return ((clock() - clk_recv) >= Timeout);
}

bool FormSerialPort::isLost()
{
    if(isTimeout()){
        return ((clock() - clk_send) >= TimeoutLost);
    }
    else
    {
        return false;
    }
}
