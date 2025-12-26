#ifndef MAINWINDOW_H
#define MAINWINDOW_H


#include <memory>
#include <QMainWindow>
#include <QStackedWidget>
#include <QGridLayout>
#include "formdxflayout.h"
#include "./widgets/formsettinglayout.h"
#include "mesparser.h"
#include "modbustcpserver.h"



QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    void EShell(QString);
    void changePage(int);
    void InitToolBar(void);
    void DelayInit(void);
    void InitLoadDxf();
    ModbusTCPServer modbusServer;
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    void closeEvent(QCloseEvent *event);
    static size_t getLEDQty(int mapIdx);
    static MESParser * getMESParser();
    enum{
        CHANGE_PROJECT,
        ADD_NEW_PROJECT
    };
private:
    QTimer timerUpdateResult;
    // std::mutex mtx_listWrapMat;
    // std::list<WrapMat> listWrapMat;
    MESParser mesParser;
    FormdxfLayout * dxflayout = nullptr;
    FormSettingLayout *settingLayout = nullptr;
    Ui::MainWindow *ui;
    QGridLayout * stackLayout = nullptr;
    std::unique_ptr<QStackedWidget> stackWidget;
    std::mutex mtxCmd;
    std::list<std::pair<int,QString>> commandList;
 };
#endif // MAINWINDOW_H
