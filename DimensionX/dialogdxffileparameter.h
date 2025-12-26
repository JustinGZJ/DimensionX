#ifndef DIALOGDXFFILEPARAMETER_H
#define DIALOGDXFFILEPARAMETER_H

#include <QDialog>
#include <QTimer>
#include <QString>

namespace Ui {
class DialogDxfFileParameter;
}

class DialogDxfFileParameter : public QDialog
{
    Q_OBJECT

public:
    explicit DialogDxfFileParameter(int _idx = 0, QWidget *parent = nullptr);
    ~DialogDxfFileParameter();

    // c++ 用 functional   qt建议用signals，这里只是一个示范
    std::function<bool(QString, int)> cb_loadDxfFile = nullptr;
    std::function<void(int)> cb_updatePath = nullptr;
    bool hasChangedStartFrom = false;

    // 刷新补偿X和补偿Y的显示（用于配方切换时更新）
    void refreshOffsetDisplay();

private slots:
    void on_pushButton_SaveOffset_clicked();


private:
    int idx = 0;
    Ui::DialogDxfFileParameter *ui;
    QTimer timer;
};

#endif // DIALOGDXFFILEPARAMETER_H
