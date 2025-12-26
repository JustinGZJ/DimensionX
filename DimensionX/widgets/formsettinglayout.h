#ifndef FORMSETTINGLAYOUT_H
#define FORMSETTINGLAYOUT_H

#include <QWidget>
#include <QTableWidget>
#include <opencv.hpp>

#include "../../DimensionPLC/formplc.h"
#include "../SerialPortEx/SerialPortEx/formserialport.h"
#include "mlistwidget.h"
#include "mtablewidget.h"
#include "machine.h"

extern bool DebugMode;
namespace Ui {
class FormSettingLayout;
}

class FormSettingLayout : public QWidget
{
    Q_OBJECT

public:
    explicit FormSettingLayout(QWidget *parent = nullptr);
    ~FormSettingLayout();

    void switchParameter();
    bool isConnectedPLC(){
        if(nullptr == formPLC){
            return false;
        }
        return formPLC->threadPLC.getConnectState();
    }

    std::vector<QString> UpdateProject();
   // bool getRecheckState(int mapIdx = 0);
    void UpdateSortData(std::vector<Machine::CheckPoint> Data, int mapIdx);
    void RecheckDataClear(int mapIdx);
    void AppendRecheckData(Machine::CheckPoint Data, int mapIdx);
    size_t RecheckDataSize(int mapIdx);

    void UserActionWhenGetData(QVector<unsigned short> Data, int idx);
public slots:
    void sendPLCData(std::vector<unsigned short> data, int address, int cmd = PLC_WRITE, const char * area = "D", int NeedBack = 1);

private slots:

    void on_pushButton_SetVA_1_clicked();

    void on_pushButton_SetVA_2_clicked();

    void on_pushButton_BrightnessSet_1_clicked();

    void on_pushButton_ConnectPLC_clicked();

    void on_pushButton_ConnectPLC_Test_clicked();

    void on_pushButton_AddPrj_clicked();

    void on_pushButton_BrightnessSet_2_clicked();

    void on_pushButton_NeedRecheckEmpty_1_clicked();

    void on_pushButton_NeedRecheckEmpty_2_clicked();

signals:
    void changeProject(QStringList, QString);

private:

    std::mutex mtx;
    //排序好的灯珠
    std::vector<Machine::CheckPoint> SortedData[2];
    //需要复检检测的灯珠
    std::vector<Machine::CheckPoint> RecheckData[2];

    Ui::FormSettingLayout *ui;

    MListWidget* ListTotal = nullptr;
    MListWidget* ListOK = nullptr;
    MListWidget* ListRepeatCheck = nullptr;
    QStringList Total, OKList, RepeatCheckList;


    FormSerialPort* serialPort1 = nullptr;
    FormSerialPort* serialPort2 = nullptr;
    FormPLC * formPLC;// = new FormPLC();

    MTableWidget  *TableParaMgr = nullptr;
    bool UpdateSelPrj = true;
};

#endif // FORMSETTINGLAYOUT_H
