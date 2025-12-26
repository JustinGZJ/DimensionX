#ifndef MESPARSER_H
#define MESPARSER_H
#include "Singleton.h"

#include <QThread>
#include <QWaitCondition>
#include <QMutex>
#include <QComboBox>
#include <QObject>

/*



*/

class MESParser : public QThread
{
    Q_OBJECT
    SINGLETON(MESParser)
public:
    MESParser(int port = 5555);
    void run();
    void stopThread();
    void setPort(int p){port = p;}
    //返回结果，输入得到的json字符串
    QString parser(QString Input);

    void registerProject(QComboBox * comboBox);
    QStringList getProjectNames();

signals:
    void changeProject(int,QString);

private:
    QMutex mutex;
    QWaitCondition condition;
    bool stop = false;
    int port = 503;
    QComboBox *box = nullptr;

};

#endif // MESPARSER_H
