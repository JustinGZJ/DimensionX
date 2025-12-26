#ifndef FORMCAMERADISPLAY_H
#define FORMCAMERADISPLAY_H

#include <QWidget>

namespace Ui {
class FormCameraDisplay;
}

class FormCameraDisplay : public QWidget
{
    Q_OBJECT

public:
    explicit FormCameraDisplay(QWidget *parent = nullptr);
    ~FormCameraDisplay();

private:
    Ui::FormCameraDisplay *ui;
};

#endif // FORMCAMERADISPLAY_H
