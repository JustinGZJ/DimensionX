#ifndef FORMCAMERAPANNEL_H
#define FORMCAMERAPANNEL_H

#include <QWidget>

namespace Ui {
class FormCameraPannel;
}

class FormCameraPannel : public QWidget
{
    Q_OBJECT

public:
    explicit FormCameraPannel(QWidget *parent = nullptr);
    ~FormCameraPannel();

signals:
    void loadImage(QString Path);
    void batchTestImages(QString Path);
    void snapImage();
    void testImage();
    void drawROI();

private slots:
    void on_pushButton_LoadImage_clicked();

    void on_pushButton_LoadDir_clicked();

    void on_pushButton_Snap_clicked();

    void on_pushButton_Test_clicked();

    void on_pushButton_DrawROI_clicked();

    void on_pushButton_SaveImage_clicked();

private:
    Ui::FormCameraPannel *ui;
};

#endif // FORMCAMERAPANNEL_H
