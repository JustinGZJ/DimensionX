#ifndef FORMINSPECTCAM_H
#define FORMINSPECTCAM_H

#include <QWidget>

namespace Ui {
class FormInspectCam;
}

class FormInspectCam : public QWidget
{
    Q_OBJECT

public:
    explicit FormInspectCam(QWidget *parent = nullptr);
    ~FormInspectCam();

private slots:
    void on_pushButton_clicked();

private:
    Ui::FormInspectCam *ui;
};

#endif // FORMINSPECTCAM_H
