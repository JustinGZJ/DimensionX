#ifndef DIALOGSETTINGCHECKLEAK_H
#define DIALOGSETTINGCHECKLEAK_H

#include <QDialog>
#include "hallabel.h"
#include "wrapmat.h"

namespace Ui {
class DialogSettingCheckLeak;
}

struct DialogSettingCheckLeakPrameter
{
    double BrightnessUpper = 168;
    double BrightnessLower = 64;

    double LeakThreshHold = 128;
    double LeakArea = 200;
    double LeakBias = 12;

};


class DialogSettingCheckLeak : public QDialog
{
    Q_OBJECT

public:
    explicit DialogSettingCheckLeak(int,QWidget *parent = nullptr);
    ~DialogSettingCheckLeak();

private slots:
    void on_pushButton_ApplyParameter_clicked();

    void on_pushButton_EnableCheck_clicked();

    void on_pushButton_EnableBiasCheck_clicked();

    void on_pushButton_LoadImage_clicked();

    void on_pushButton_Test_clicked();

private:
    void flashHighlightLeds();

private:
    Ui::DialogSettingCheckLeak *ui;
    int MapIdx = 0;
    HALLabel * m_halLabel = nullptr;
};

#endif // DIALOGSETTINGCHECKLEAK_H
