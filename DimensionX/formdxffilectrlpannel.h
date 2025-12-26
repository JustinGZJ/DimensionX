#ifndef FORMDXFFILECTRLPANNEL_H
#define FORMDXFFILECTRLPANNEL_H

#include <QWidget>
#include <QComboBox>
#include "widgets/formcct.h"

namespace Ui {
class FormDxfFileCtrlPannel;
}

class FormDxfFileCtrlPannel : public QWidget
{
    Q_OBJECT

public:
    explicit FormDxfFileCtrlPannel(QWidget *parent = nullptr);
    ~FormDxfFileCtrlPannel();
    void setEditText(QString);
    QComboBox * getProjectComboBox();
    FormCCT * formCCT = nullptr;

public slots:
    void UpdateProjectSelection(QStringList names, QString name);
    void UpdateProjectWithName(QString name);

private slots:
    // void on_pushButton_load_clicked();

    void on_pushButton_EditParameter_clicked();

    // void on_pushButton_Sort_clicked();

    //void on_pushButton_EnableCheck_clicked();

    void on_pushButton_SaveCCT_clicked();

signals:
    void pushButton_SaveCCT();
    void pushButton_load();
    void pushButton_EditPara();
    void sort(int align, int method);
    void changeProject(QString name);


private:
    bool isUpdateComboxPrjIng = false;
    QTimer timer;
    Ui::FormDxfFileCtrlPannel *ui;
};

#endif // FORMDXFFILECTRLPANNEL_H
