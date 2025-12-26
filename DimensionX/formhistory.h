#ifndef FORMHISTORY_H
#define FORMHISTORY_H

#include <QWidget>
#include <QTextBrowser>
#include <QGridLayout>
#include <QTimer>

#include <memory>
#include <mutex>



namespace Ui {
class FormHistory;
}

class FormHistory : public QWidget
{
    Q_OBJECT

public:

    //全局唯一记录历史错误的也要用单例,凡是无法重复使用的 用单例
    template<typename _T = FormHistory>
    static _T * Ins(){
        static _T * t = nullptr;
        static std::mutex mtx;
        if(nullptr == t)
        {
            std::lock_guard<std::mutex> lck(mtx);
            if(nullptr == t)
            {
                t = new _T;
            }
        }
        return t;
    }
    explicit FormHistory(QWidget *parent = nullptr);
    ~FormHistory();

    void addInfo(QString Error);

private:
    void showHistory();
    Ui::FormHistory *ui;
    std::shared_ptr<QTextBrowser> textBrower;
    QGridLayout* gridLayout = nullptr;
    std::mutex mtx;
    QStringList HistoryError;
    QTimer timer;
    int HistoryLength = 100;

};

#endif // FORMHISTORY_H
