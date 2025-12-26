#ifndef FORMCAMERALAYOUT_H
#define FORMCAMERALAYOUT_H

#include <QWidget>
#include <QGridLayout>
#include <QToolBar>
#include "hallabel.h"
#include <wrapmat.h>

#include "machine.h"

namespace Ui {
class FormCameraLayout;
}

class FormCameraLayout : public QWidget
{
    Q_OBJECT

public:
    explicit FormCameraLayout(QWidget *parent = nullptr);
    ~FormCameraLayout();
    void resizeEvent(QResizeEvent*);
    void Init();
    void DispImage(const WrapMat & Image, int mapIdx  ,bool isShowResult = false);
    void FlushDisplay(int mapIdx){
        label[mapIdx]->FlushBuffer();
    }

signals:
    QString LoadImageName();

private:
    bool isInit = false;
    QGridLayout * layoutDisp = nullptr;
    QToolBar * toolBar = nullptr;
 //   HALLabel * label1;// = new HALLabel();
 //   HALLabel * label2;// = new HALLabel();
    HALLabel  *  label[MACHINE_CHANNEL];
    int CurrentWindowIndex = 0;
    Ui::FormCameraLayout *ui;
};

#endif // FORMCAMERALAYOUT_H
