#include "threadsaveimage.h"
#include <QDir>
#include <QDebug>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTextStream>

static cv::Scalar saveColorFromName(const std::string &colorStr)
{
    if(colorStr == "green"){
        return cv::Scalar(0, 255, 0);
    }
    if(colorStr == "blue"){
        return cv::Scalar(255, 0, 0);
    }
    if(colorStr == "cyan"){
        return cv::Scalar(255, 255, 0);
    }
    return cv::Scalar(0, 0, 255);
}

static QString saveResultName(int result)
{
    if(result & WrapMat::RESULT::NG){
        return "NG";
    }
    if(result & WrapMat::RESULT::RECHECK){
        return "RECHECK";
    }
    if(result & WrapMat::RESULT::OK){
        return "OK";
    }
    return "UNCHECK";
}

static int saveTextY(int baseY, int minY)
{
    return baseY > minY ? baseY : minY;
}

static QString fixedText(double value)
{
    return QString::number(value, 'f', 2);
}

static void cleanExpiredImageDirs(const QString &saveRootPath, int keepDays)
{
    QDir rootDir(saveRootPath);
    if(!rootDir.exists()){
        return;
    }

    QDate expireDate = QDate::currentDate().addDays(-keepDays);
    const QStringList dirs = rootDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for(const QString &subdir : dirs){
        QDate dirDate = QDate::fromString(subdir, "yyyyMMdd");
        if(dirDate.isValid() && dirDate < expireDate){
            QDir expiredDir(rootDir.filePath(subdir));
            if(!expiredDir.removeRecursively()){
                qDebug() << "failed to remove expired image directory:" << expiredDir.absolutePath();
            }
        }
    }
}

// 分析NG的具体原因并返回分类名称
static QString getNGReason(const WrapMat &wMat)
{
    // 1. 检查是否为 NotFound（YOLO未检测到目标）
    if(wMat.Infos.empty()){
        return "NotFound";
    }

    // 2. 检查检测结果中的类别名称
    for(const auto &info : wMat.Infos){
        QString classes = QString::fromStdString(info.Classes);

        // 亮度过高
        if(classes.contains("bright", Qt::CaseInsensitive)){
            return "Bright";
        }

        // 漏光检测：No LED
        if(classes.contains("No LED", Qt::CaseInsensitive)){
            return "NoLED";
        }

        // 漏光检测：LED偏心
        if(classes.contains("Bias", Qt::CaseInsensitive) || classes.contains("偏心", Qt::CaseInsensitive)){
            return "Bias";
        }

        // 漏光检测：漏光
        if(classes.contains("Leak", Qt::CaseInsensitive) || classes.contains("漏光", Qt::CaseInsensitive)){
            return "Leak";
        }

        // 根据NG类别名称细分
        if(classes.contains("Scratch", Qt::CaseInsensitive) || classes.contains("划伤", Qt::CaseInsensitive)){
            return "ClassNG_Scratch";
        }
        if(classes.contains("Leak", Qt::CaseInsensitive) || classes.contains("漏光", Qt::CaseInsensitive)){
            return "ClassNG_Leak";
        }
        if(classes.contains("LightOff", Qt::CaseInsensitive) || classes.contains("灯灭", Qt::CaseInsensitive)){
            return "ClassNG_LightOff";
        }
        if(classes.contains("Abnormal", Qt::CaseInsensitive) || classes.contains("异常", Qt::CaseInsensitive)){
            return "ClassNG_Abnormal";
        }
        if(classes.contains("Damaged", Qt::CaseInsensitive) || classes.contains("损坏", Qt::CaseInsensitive)){
            return "ClassNG_Damaged";
        }

        // 类别NG（YOLO检测到的类别属于NG类，但不在上述细分中）
        if(!WrapMat::contains(WrapMat::getClassesOK(), info.Classes) &&
           !WrapMat::contains(WrapMat::getClassesRecheck(), info.Classes)){
            return "ClassNG_Other";
        }
    }

    // 3. 其他NG原因
    return "Other";
}

static QJsonObject infoToJson(const WrapMat::Info &info)
{
    QJsonObject obj;
    obj["class_id"] = info.ClassesID;
    obj["class_name"] = QString::fromStdString(info.Classes);
    obj["confidence"] = info.confidence;
    obj["brightness"] = info.Brightness;
    obj["cct"] = info.CCT;
    obj["led_bias"] = info.LED_Bias;
    obj["led_leak_area"] = info.LED_LeakArea;
    obj["overlap_ratio"] = info.OverLapRatio;
    obj["color"] = QString::fromStdString(info.ColorStr);

    QJsonObject rect;
    rect["x"] = info.rect.x;
    rect["y"] = info.rect.y;
    rect["width"] = info.rect.width;
    rect["height"] = info.rect.height;
    obj["rect"] = rect;
    return obj;
}

static QJsonArray infosToJson(const std::vector<WrapMat::Info> &infos)
{
    QJsonArray arr;
    for(const auto &info : infos){
        arr.append(infoToJson(info));
    }
    return arr;
}

static cv::Mat buildMarkedImage(const WrapMat &mat)
{
    if(mat.Image.empty()){
        return cv::Mat();
    }

    cv::Mat marked = mat.Image.clone();
    if(1 == marked.channels()){
        cv::cvtColor(marked, marked, cv::COLOR_GRAY2BGR);
    }

    cv::rectangle(marked,
                  cv::Point((int)mat.ROI_C1, (int)mat.ROI_R1),
                  cv::Point((int)mat.ROI_C2, (int)mat.ROI_R2),
                  cv::Scalar(255, 255, 0),
                  2);

    const auto &drawInfos = mat.Infos.empty() ? mat.TotalInfos : mat.Infos;
    for(const auto &info : drawInfos){
        cv::Scalar color = saveColorFromName(info.ColorStr);
        cv::rectangle(marked, info.rect, color, 2);

        QString classText = QString::fromStdString(info.Classes) + ":" + fixedText(info.confidence);
        cv::putText(marked, classText.toStdString(),
                    cv::Point(info.rect.x, saveTextY(info.rect.y + 18, 18)),
                    cv::FONT_HERSHEY_SIMPLEX, 0.55, color, 1);
        cv::putText(marked, ("V:" + QString::number((int)info.Brightness)).toStdString(),
                    cv::Point(info.rect.x, saveTextY(info.rect.y + 36, 36)),
                    cv::FONT_HERSHEY_SIMPLEX, 0.55, color, 1);
        cv::putText(marked, ("C:" + QString::number((int)info.CCT)).toStdString(),
                    cv::Point(info.rect.x, saveTextY(info.rect.y + 54, 54)),
                    cv::FONT_HERSHEY_SIMPLEX, 0.55, color, 1);
        if(info.LED_Bias > 0.0){
            cv::putText(marked, ("Bias:" + fixedText(info.LED_Bias)).toStdString(),
                        cv::Point(info.rect.x, saveTextY(info.rect.y + 72, 72)),
                        cv::FONT_HERSHEY_SIMPLEX, 0.55, color, 1);
        }
        if(info.LED_LeakArea > 0.0){
            cv::putText(marked, ("Leak:" + fixedText(info.LED_LeakArea)).toStdString(),
                        cv::Point(info.rect.x, saveTextY(info.rect.y + 90, 90)),
                        cv::FONT_HERSHEY_SIMPLEX, 0.55, color, 1);
        }
    }

    QString title = "Result:" + saveResultName(mat.Result) + " Cost:" + QString::number(mat.costTime) + "ms";
    cv::putText(marked, title.toStdString(), cv::Point(10, 28), cv::FONT_HERSHEY_SIMPLEX,
                0.8, saveColorFromName(mat.ColorStr), 2);

    return marked;
}

static void writeMarkInfo(const QString &filename, const WrapMat &mat)
{
    QJsonObject root;
    root["result"] = saveResultName(mat.Result);
    root["result_flag"] = mat.Result;
    root["result_text"] = mat.ResultStr;
    root["color"] = QString::fromStdString(mat.ColorStr);
    root["camera_index"] = mat.CameraIndex;
    root["snap_index"] = mat.SnapIndex;
    root["cost_time_ms"] = QString::number(mat.costTime);
    root["time_stamp_snap"] = QString::number(mat.timeStampSnap);
    root["time_stamp_evt"] = QString::number(mat.timeStampEvt);

    QJsonObject roi;
    roi["r1"] = mat.ROI_R1;
    roi["c1"] = mat.ROI_C1;
    roi["r2"] = mat.ROI_R2;
    roi["c2"] = mat.ROI_C2;
    root["roi"] = roi;

    root["mark_infos"] = infosToJson(mat.Infos);
    root["total_infos"] = infosToJson(mat.TotalInfos);

    QFile file(filename);
    if(file.open(QIODevice::WriteOnly | QIODevice::Text)){
        file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
        file.close();
    }
    else{
        qDebug() << "Failed to open mark info file for writing:" << filename;
    }
}

ThreadSaveImage::ThreadSaveImage(QObject *parent)
    : QThread{parent}
{
    cleanExpiredImageDirs("./data", 7);
}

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
            QString SaveMarkedPath =  SaveRootPath + "/" + Today + "/marked";
            QString SaveMarkInfoPath =  SaveRootPath + "/" + Today + "/mark_info";
            if (!dir.exists(SavePath)) {
                dir.mkpath(SavePath);
            }

            if (!dir.exists(SaveClassesPath)) {
                dir.mkpath(SaveClassesPath);
            }

            if (!dir.exists(SaveMarkedPath)) {
                dir.mkpath(SaveMarkedPath);
            }

            if (!dir.exists(SaveMarkInfoPath)) {
                dir.mkpath(SaveMarkInfoPath);
            }

            // 创建分类保存的子目录
            QDir ngSaveDir(SaveRootPath + "/" + Today + "/NG");
            if (!ngSaveDir.exists()) {
                ngSaveDir.mkpath(".");
                // 创建NG子分类目录
                ngSaveDir.mkpath("NotFound");
                ngSaveDir.mkpath("ClassNG_Scratch");
                ngSaveDir.mkpath("ClassNG_Leak");
                ngSaveDir.mkpath("ClassNG_LightOff");
                ngSaveDir.mkpath("ClassNG_Abnormal");
                ngSaveDir.mkpath("ClassNG_Damaged");
                ngSaveDir.mkpath("ClassNG_Other");
                ngSaveDir.mkpath("Bright");
                ngSaveDir.mkpath("NoLED");
                ngSaveDir.mkpath("Bias");
                ngSaveDir.mkpath("Leak");
                ngSaveDir.mkpath("Other");
            }

            // 根据检测结果确定保存目录
            QString saveSubDir;
            QString resultStr;
            if(currentMat.Result & WrapMat::RESULT::NG){
                resultStr = "NG";
                saveSubDir = getNGReason(currentMat);
            }
            else if(currentMat.Result & WrapMat::RESULT::RECHECK){
                resultStr = "RECHECK";
                saveSubDir = "RECHECK";
            }
            else if(currentMat.Result & WrapMat::RESULT::OK){
                resultStr = "OK";
                saveSubDir = "OK";
            }
            else{
                resultStr = "UNCHECK";
                saveSubDir = "Other";
            }

            // 如果是NG图片，保存到分类目录
            QString ngClassPath;
            if(resultStr == "NG"){
                ngClassPath = SaveRootPath + "/" + Today + "/NG/" + saveSubDir;
            }

            QString name = "img_" + QDateTime::currentDateTime().toString("HHmmss_zzz");
            QString filename = SavePath + "/" + name + ".jpg";
            QString labelFilename =  SaveClassesPath + "/" + name + ".txt";
            QString markedFilename = SaveMarkedPath + "/" + name + "_marked.jpg";
            QString markInfoFilename = SaveMarkInfoPath + "/" + name + ".json";
            // NG分类保存路径
            QString ngClassFilename = ngClassPath.isEmpty() ? "" : ngClassPath + "/" + name + ".jpg";

            try{
                if(!currentMat.Image.empty()){
                    cv::imwrite(filename.toStdString(), currentMat.Image);
                    // 如果是NG图片，同时保存到分类目录
                    if(!ngClassFilename.isEmpty()){
                        cv::imwrite(ngClassFilename.toStdString(), currentMat.Image);
                    }
                }

                cv::Mat markedImage = buildMarkedImage(currentMat);
                if(!markedImage.empty()){
                    cv::imwrite(markedFilename.toStdString(), markedImage);
                }

                writeMarkInfo(markInfoFilename, currentMat);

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
        }
        mutex.unlock();
    }
}
