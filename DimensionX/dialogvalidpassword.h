#ifndef DIALOGVALIDPASSWORD_H
#define DIALOGVALIDPASSWORD_H

#include <QDialog>
#include <QString>



namespace Ui {
class DialogValidPassWord;
}

class DialogValidPassWord : public QDialog
{
    Q_OBJECT

public:
    explicit DialogValidPassWord(QString * PassWord,QWidget *parent = nullptr);
    ~DialogValidPassWord();

private slots:
    void on_pushButton_Comfirm_clicked();

    void on_pushButton_Cancel_clicked();

private:
    Ui::DialogValidPassWord *ui;
    QString * PassWord =nullptr;
};

#endif // DIALOGVALIDPASSWORD_H
