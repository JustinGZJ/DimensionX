#ifndef FORMSERIALPORT_H
#define FORMSERIALPORT_H

#include <QtSerialPort/QSerialPortInfo>
#include <QtSerialPort/QSerialPort>
#include <QWidget>
#include <unordered_map>
#include <mutex>
#include <memory>
#include "SerialPortEx_global.h"

#define Baund1200       "1200"
#define Baund2400       "2400"
#define Baund4800       "4800"
#define Baund9600       "9600"
#define Baund19200      "19200"
#define Baund38400      "38400"
#define Baund57600      "57600"
#define Baund115200     "115200"
#define DATA7           "7"
#define DATA8           "8"
#define PARNONE         "None"
#define PARODD          "Odd"
#define PAREVEN         "Even"
#define STOP1           "1"
#define STOP1D5         "1.5"
#define STOP2           "2"

typedef void (__stdcall* _SerialsNotify)(void * p);

namespace Ui {
class FormSerialPort;
}


class SERIALPORTEX_EXPORT FormSerialPort : public QWidget
{
    Q_OBJECT
public:
    explicit FormSerialPort(QWidget *parent = nullptr);
    virtual ~FormSerialPort();

    void setTitle(QString title);
    void setContent(QString content);
    QStringList listPort();
    bool setDefaultPara(QString com, QString baud = Baund9600, QString parity = PARNONE,
                        QString databit = DATA8, QString stopbit = STOP1, bool isToOpen = false);

    qint64 Write(QByteArray Bytes);
    QByteArray & GetBuffer();
    void ClearBuffer();
    clock_t getLastRecvClock();
    bool isOpened();
    bool isLost();
    bool isTimeout();
    void setTimeOut(clock_t v = 100) {Timeout = v;}
    void setTimeOutLost(clock_t v = 2000) {TimeoutLost = v;}

    QString currentCom();
    QString currentBaud();
    QString currentData();
    QString currentParity();
    QString currentStop();

    static unsigned short CrcModbus16(unsigned char* data_value, unsigned char data_length);
signals:
    void changeCom();
    void changeBaud();
    void changeData();
    void changeParity();
    void changeStop();
    void connectState(bool);
    void Notify();

private slots:
    void on_pushButton_StartSerials_clicked();

private:
    void refreshContent();

    //map string to int
    std::unordered_map<QString,int> CUniMap,BUniMap,PUniMap,DUniMap,SUniMap;
    std::unordered_map<QString,int> CUniIdx,BUniIdx,PUniIdx,DUniIdx,SUniIdx;

    clock_t clk_send = clock(), clk_recv = clock();
    QByteArray Buffer;
    bool isPortOpened = false;
    const qsizetype BufferLen = 10000; //10k
    clock_t TimeoutLost = 2000;
    clock_t Timeout = 100;
    QString contentText;
    QString lastTxText;
    QString lastTxFullText;
    std::shared_ptr<QSerialPort> serialPort;
    Ui::FormSerialPort *ui;
};

#endif // FORMSERIALPORT_H
