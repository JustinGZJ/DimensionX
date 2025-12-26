#include "threadsaveimage.h"
#include <QDir>
#include <QDebug>

ThreadSaveImage::ThreadSaveImage(QObject *parent)
    : QThread{parent}
{}

void ThreadSaveImage::run()
{
    QString SaveRootPath = "./data";
    QDir dir("./");

    qDebug() << "start save thread";
    while (!stop) {
        mutex.lock();
        if (lstMat.isEmpty()) {
            condition.wait(&mutex); // 如果列表为空，等待新图像
        }

        while (!lstMat.isEmpty()) {
            WrapMat currentMat = lstMat.takeFirst();

            QString Today = QDate::currentDate().toString("yyyyMMdd");
            QString SavePath =  SaveRootPath + "/" + Today + "/images";
            QString SaveClassesPath =  SaveRootPath + "/" + Today + "/label";
            if (!dir.exists(SavePath)) {
                dir.mkpath(SavePath);
            }

            if (!dir.exists(SaveClassesPath)) {
                dir.mkpath(SaveClassesPath);
            }

            QString name = "img_" + QDateTime::currentDateTime().toString("HHmmss_zzz");
            QString filename = SavePath + "/" + name + ".jpg";
            QString labelFilename =  SaveClassesPath + "/" + name + ".txt";

            try{
                if(!currentMat.TotalInfos.empty()){
                    float Width =  (float)currentMat.Image.cols;
                    float Height =  (float)currentMat.Image.rows;
                    QString labelInfo;
                    for(auto & info: currentMat.TotalInfos){
                        int Id = info.ClassesID;
                        float cx = ((float)info.rect.x + (float)info.rect.width)/2;
                        float cy = ((float)info.rect.y + (float)info.rect.height)/2;
                        float fw = (float)info.rect.width;
                        float fh = (float)info.rect.height;
                        cx = cx/Width;
                        cy = cy/Height;
                        fw = fw/Width;
                        fh = fh/Height;
                        labelInfo = QString::number(Id) + " " + QString::number(cx) + " " +
                                    QString::number(cy) + " " + QString::number(fw) + " " + QString::number(fh) + "\n";
                    }

                    cv::imwrite(filename.toStdString(), currentMat.Image);
                    QFile labelFile(labelFilename);
                    if (labelFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
                        QTextStream out(&labelFile);
                        out << labelInfo;
                        labelFile.close();
                    } else {
                        qDebug() << "Failed to open label file for writing: " << labelFilename;
                    }
                }
            }catch(cv::Exception & E){
                (void)E;
            }
            // 删除7天前的数据
            QStringList dirs = dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
            QDate sevenDaysAgo = QDate::currentDate().addDays(-7);
            foreach (const QString &subdir, dirs) {
                QDate dirDate = QDate::fromString(subdir, "yyyyMMdd");
                if (dirDate.isValid() && dirDate < sevenDaysAgo) {
                    dir.rmdir(SaveRootPath + "/" + subdir);
                }
            }
        }
        mutex.unlock();
    }
}
