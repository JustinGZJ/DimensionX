#ifndef FORMPLC_H
#define FORMPLC_H

#include <QDialog>
#include <mutex>
#include <list>
#include "threadplc.h"

namespace Ui {
class FormPLC;
}




#define ROBOT_OP_NONE 0
#define ROBOT_OP_JOG 1
#define ROBOT_OP_REMOTE 2
#define ROBOT_OP_MOVE 7
#define ROBOT_OP_SETSPEED 8
#define ROBOT_OP_MOVJ 9
#define ROBOT_OP_SETREMOTE 10
#define ROBOT_OP_RUN 11
#define ROBOT_OP_BASEPOINT 12

#define PLC_WRITE 3
#define PLC_READ 4
#define PLC_CONNECT 5
#define PLC_DISCONNECT 6


class DIMENSIONPLC_EXPORT FormPLC : public QDialog
{
    Q_OBJECT

public:
    explicit FormPLC(QWidget *parent = nullptr);
    ~FormPLC();
    void Init(QString Ip, int host = 5000, int CoreAffity = -1);
    void WriteData(QString Area = "D", QByteArray Data = QByteArray(), int AddressStart = 0, int DataLength = 1);
    QByteArray ReadData(QString Area = "D", int AddressStart = 0, int DataLength = 1);

    ThreadPLC threadPLC;
signals:
    //return datas and start address, and area, or datelen = QVector<short>.size()
    void dataReady(QVector<unsigned short>, int, const char *);
    //ip
    void changeIp(QString);
private slots:
    void on_pushButton_Connect_clicked();

    void on_pushButton_WriteData_clicked();

private:
    Ui::FormPLC *ui;
    int host = 5000;

};

#endif // FORMPLC_H
