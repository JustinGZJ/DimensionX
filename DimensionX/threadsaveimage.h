#ifndef THREADSAVEIMAGE_H
#define THREADSAVEIMAGE_H

#include <QThread>
#include <QWaitCondition>
#include <QMutex>
#include "wrapmat.h"

class ThreadSaveImage : public QThread
{
    Q_OBJECT
public:
    explicit ThreadSaveImage(QObject *parent = nullptr);
    virtual void run();
    void addMat(const WrapMat& wMat) {
        if(lstMat.size() > 100){
            return;
        }
        QMutexLocker locker(&mutex);
        lstMat.append(wMat);
        condition.wakeOne(); // 唤醒处理线程
    }

    void stopThread() {
        QMutexLocker locker(&mutex);
        stop = true;
        condition.wakeOne(); // 确保即使在等待时也能退出
    }

private:
    QMutex mutex;
    QWaitCondition condition;
    QList<WrapMat> lstMat;
    bool stop = false;
};

#endif // THREADSAVEIMAGE_H
