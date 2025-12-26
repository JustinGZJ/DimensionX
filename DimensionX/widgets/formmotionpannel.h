#ifndef FORMMOTIONPANNEL_H
#define FORMMOTIONPANNEL_H

#include <QWidget>

namespace Ui {
class FormMotionPannel;
}

class FormMotionPannel : public QWidget
{
    Q_OBJECT

public:
    explicit FormMotionPannel(QWidget *parent = nullptr);
    ~FormMotionPannel();

private:
    Ui::FormMotionPannel *ui;
    int SpeedRatio = 50;
};

#endif // FORMMOTIONPANNEL_H
