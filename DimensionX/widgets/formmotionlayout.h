#ifndef FORMMOTIONLAYOUT_H
#define FORMMOTIONLAYOUT_H

#include <QWidget>
#include <QGridLayout>


namespace Ui {
class FormMotionLayout;
}

class FormMotionLayout : public QWidget
{
    Q_OBJECT

public:
    explicit FormMotionLayout(QWidget *parent = nullptr);
    ~FormMotionLayout();

private:
    Ui::FormMotionLayout *ui;
    QGridLayout * gridLayout = nullptr;
    const int PannelWidth = 350;
};

#endif // FORMMOTIONLAYOUT_H
