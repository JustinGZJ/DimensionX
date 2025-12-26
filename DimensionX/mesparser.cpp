#include "pch.h"
#include "mesparser.h"
#include "chrono"
#include "thread"
#include "../third_party/zeromq/include/zmq.hpp"
#include "jsonConfig.h"
#include "cvalgrothim.h"
#include "wrapmat.h"
#include "mainwindow.h"
#include "machine.h"



#define MES_NAME "name"

#define MES_OK_TYPE "OK_TYPE"
#define MES_RECHECK_TYPE "RECHECK_TYPE"


#define MES_PARAMETER "Parameter"
#define MES_DXFPATH "DXF_PATH"
//hsv的v，并不是电压的v
#define MES_V_UPPER "BrightnessUpper"
#define MES_V_LOWER "BrightnessLower"

//电压的v
#define MES_V "V"
#define MES_A "A"



#define MES_RUNNINGSTATE "RunState"



int runState = 0;

MESParser::MESParser(int _port) :port(_port)
{

}

void MESParser::registerProject(QComboBox *comboBox){
    box = comboBox;
}

QStringList MESParser::getProjectNames(){
    QStringList items;
    if(nullptr == box){
        return items;
    }
    else{
        int itemCount = box->count();
        for (int i = 0; i < itemCount; ++i) {
            items.append(box->itemText(i));
        }
        return items;
    }
}


QString MESParser::parser(QString input){
    QJsonDocument jsonDoc = QJsonDocument::fromJson(input.toUtf8());
    if (jsonDoc.isNull() || !jsonDoc.isObject()) {
        return "{\"error\": \"Invalid JSON\"}";
    }
    QJsonObject jsonObj = jsonDoc.object();
    QJsonObject responseObj;

    //工单号
    // 如果是查询，则解析查询字段，因为可能含其他的字段
    if (jsonObj.contains("query") && jsonObj["query"].isArray()) {
        QJsonArray queryArray = jsonObj["query"].toArray();  // 定义 queryArray
        for (const QJsonValue &queryVal : queryArray) {
            QString query = queryVal.toString();
            /*
                功能，查询该设备有哪些项目名字
                输入     {"query" : ["projects"]}
                返回     {"projects" : ["maxlite" , "example"]}
            */
            if (query == "projects") {
                auto projects = getProjectNames();
                QJsonArray projectNames;
                for (auto &name : projects) {
                    projectNames.append(name);
                }
                responseObj["projects"] = projectNames;
            }   
            else if(query == "project"){
                /*
                    功能，查询当前项目所有参数
                    输入     {"query" : ["project"]}
                    返回
                    {
                        "project": { 
                            "name":        "maxlite",
                            "stamp" :      167773421,
                            "RunState"     1
                            "LEDQty" :     [384,192],
                            "LED_TYPE" :   ["LED1","LED2","LED3"],
                            "OK_TYPE" : ["LED1", "LED2"],
                            "RECHECK_TYPE" : ["LED5", "LED6"],
                            "Statistic":      [{"CHECKED" : 130} , {"NG":123}, {"OK": 7}, {"LED_NG" : 123}, {"LED_OK" :223} ],
                            "Parameter":    [[{"BrightnessUpper" : 128}, {"BrightnessLower": 128}],
                                            [{"BrightnessUpper" : 128}, {"BrightnessLower": 128}]]
                        }
                    }

                    参数说明:
                        name 项目名称
                        stamp 时间戳
                        "RunState"     0停止   1复位   2运行
                        LEDQty 通道1 通道2的灯珠数量
                        LED_TYEP 用于检测的灯珠类别，包含漏光（Leak），划伤（Scratch），损坏（Damageed）等
                        OK_TYPE 适用于该项目良品类型
                        RECHCHECKPTYPE  需要复检的类别，一般是不亮的需要复检
                        Ptatistic 统计数据， checked 已经检测的灯珠数  ng ng数量 ok ok数量     scratch 划伤数量
                        Parameter 该项目的其他参数，一般包含电压 电流 漏光面积等

                */
                QJsonObject projectObj;
                projectObj["name"] = GetPrjS(CONFIG_PRJ_NAME);
            //    projectObj["stamp"] = QString::fromLocal8Bit(timestampToString(clock64()).data());
                projectObj[MES_RUNNINGSTATE] = runState;

                QJsonArray Qty;
                Qty.append((int)MainWindow::getLEDQty(0));
                Qty.append((int)MainWindow::getLEDQty(1));
                projectObj["LEDQty"] = Qty;

                QJsonArray All;
                for(auto & name :CvAlgrothim::Ins()->getDetectionClasses()){
                    All.append(QString::fromLocal8Bit(name.c_str()));
                }
                projectObj["LED_TYPE"] = All;//QJsonArray({"LED1", "LED2", "LED3"});

                QJsonArray OKType;
                for(auto & name :WrapMat::getClassesOK()){
                    OKType.append(QString::fromLocal8Bit(name.c_str()));
                }
                projectObj["OK_TYPE"] = OKType;//QJsonArray({"LED1", "LED2", "LED3"});
                QJsonArray RecheckType;
                for(auto & name :WrapMat::getClassesRecheck()){
                    RecheckType.append(QString::fromLocal8Bit(name.c_str()));
                }
                projectObj["RECHECK_TYPE"] = RecheckType;//QJsonArray({"LED1", "LED2", "LED3"});


                QJsonObject statisticObj;
                statisticObj["CHECKED"] = 130;
                statisticObj["NG"] = 123;
                statisticObj["OK"] = 7;
                statisticObj["LED_NG"] = 123;
                statisticObj["LED_OK"] = 223;
                projectObj["Statistic"] = statisticObj;


                int idx = 0;
                QJsonArray parameterArray;
                QJsonObject param1;
                param1["BrightnessUpper"]= (int)GetSettingI(KEY_V_UPPER(idx));
                param1["BrightnessLower"]= (int)GetSettingI(KEY_V_LOWER(idx));
                param1["V"]= (float)GetSettingD(KEY_DC_VOLTAGE(idx));
                param1["A"]= (float)GetSettingD(KEY_DC_CURRENT(idx));
                param1["EnableLeakCheck"]= (int)!GetSettingI(KEY_ISCHECKLEAK(idx));
                param1["LeakThreshold"]= (int)GetSettingD(KEY_LEAK_CIRCLE_THRES(idx));
                param1["EccentrictyDistance"]= GetSettingD(KEY_LEDBIAS(idx));
                param1["LeakAreaMin"]= (float)GetSettingD(KEY_LEAKAREA_THRES(idx));
                param1["DXF_PATH"]= GetSettingS(KEY_DXF_PATH(idx)).toLocal8Bit().data();
                parameterArray.append(param1);

                idx = 1;
                QJsonObject param2;
                param2["BrightnessUpper"]= (int)GetSettingI(KEY_V_UPPER(idx));
                param2["BrightnessLower"]= (int)GetSettingI(KEY_V_LOWER(idx));
                param2["V"]= (float)GetSettingD(KEY_DC_VOLTAGE(idx));
                param2["A"]= (float)GetSettingD(KEY_DC_CURRENT(idx));
                param2["EnableLeakCheck"]= (int)!GetSettingI(KEY_ISCHECKLEAK(idx));
                param2["LeakThreshold"]= (int)GetSettingD(KEY_LEAK_CIRCLE_THRES(idx));
                param2["EccentrictyDistance"]= GetSettingD(KEY_LEDBIAS(idx));
                param2["LeakAreaMin"]= (float)GetSettingD(KEY_LEAKAREA_THRES(idx));
                param2["DXF_PATH"]= GetSettingS(KEY_DXF_PATH(idx)).toLocal8Bit().data();
                parameterArray.append(param2);

                projectObj["Parameter"] = parameterArray;
                responseObj["project"] = projectObj;
            }
        }
    }
    if (jsonObj.contains("select")) {
        auto select = jsonObj["select"].toString();  // 定义 queryArray
            /*
                功能,    选择项目
                输入     {"select" : "maxlite"}
                返回,成功     {"select" : "maxlite"}
                返回,失败     {"select" : 0}
            */
        if(getProjectNames().contains(select)){
            responseObj["select"] = select;
            emit changeProject(MainWindow::CHANGE_PROJECT,select);
        }
        else
        {
            responseObj["select"] = 0;
        }
    }


#if 1
    if (jsonObj.contains("update")) {
        /*
                    功能，修改当前项目所有参数
                    输入
{
    "update": {
        "name": "maxlite",
        "Parameter": [
            {
                "DXF_PATH": "D:/Example/lde_2013.cwg",
                "V": 32
            },
            {
                "DXF_PATH": "D:/Example/line_2013.cwg"
            }
        ]
    }
}
                */


        if (jsonObj["update"].isObject()) {
            QJsonObject updateObj = jsonObj["update"].toObject();
            QString PrjN;
            if (updateObj.contains(MES_NAME)) {
                PrjN = updateObj[MES_NAME].toString();
            }

            //注意要从所有种类中提取
            if (updateObj.contains(MES_OK_TYPE)) {
                QJsonArray okType = updateObj[MES_OK_TYPE].toArray();
                // Process 'NG_TYPE' if it exists
            }

            if (updateObj.contains("RECHECK_TYPE")) {
                QJsonArray recheckType = updateObj["RECHECK_TYPE"].toArray();
                // Process 'RECHECK_TYPE' if it exists
            }

            auto parameterArray = updateObj[MES_PARAMETER].toArray();
            int ChIndex = 0;
            for (const auto& paramVal : parameterArray) {
                QJsonObject paramObj = paramVal.toObject();
                /*
                    解析参数并修改设备参数
                */
                if (paramObj.contains(MES_V_UPPER)) {
                            int brightnessUpper = paramObj[MES_V_UPPER].toInt();
                            SetSettingS(KEY_V_UPPER(ChIndex), QString::number(brightnessUpper));
                        }
                if (paramObj.contains(MES_V_LOWER)) {
                            int brightnessLower = paramObj[MES_V_LOWER].toInt();
                            SetSettingS(KEY_V_LOWER(ChIndex), QString::number(brightnessLower));
                        }
                if (paramObj.contains(MES_V)) {
                            int value = paramObj[MES_V].toDouble();
                            SetSettingS(KEY_DC_VOLTAGE(ChIndex), QString::number(value));
                        }
                if (paramObj.contains(MES_A)) {
                            int value = paramObj[MES_A].toDouble();
                            SetSettingS(KEY_DC_CURRENT(ChIndex), QString::number(value));
                        }
                if (paramObj.contains(MES_DXFPATH)) {
                            QString dxfPath = paramObj[MES_DXFPATH].toString();
                            // Check if dxfPath ends with "cxf", "dxf", or "dwg" before saving
                            if (dxfPath.endsWith("cxf") || dxfPath.endsWith("dxf") || dxfPath.endsWith("dwg") || dxfPath.endsWith("cwg")) {
                                // Save the dxfPath
                                qDebug() << dxfPath;
                                SetSettingS(KEY_DXF_PATH(ChIndex), dxfPath);
                            }
                        }

                ChIndex++;
            }

            // Update ch1BrightNess and other parameters as needed
            if(PrjN.length() < 1){
                MSerials::SaveSettingData();
                emit changeProject(MainWindow::CHANGE_PROJECT, GetPrjS(CONFIG_PRJ_NAME));
            }
            else{
                MSerials::SaveSettingData(PrjN);
                emit changeProject(MainWindow::ADD_NEW_PROJECT, PrjN);
            }
            responseObj["update"] = "OK";
        } else {
            responseObj["update"] = "Invalid update format";
        }

    }

#endif



    return QJsonDocument(responseObj).toJson(QJsonDocument::Compact);
}

void MESParser::run()
{
    try{
    zmq::context_t context(1);
    zmq::socket_t socket(context, zmq::socket_type::rep);
    socket.bind("tcp://*:5555");  // Bind to port 5555
    std::cout << "Server started and waiting for messages..." << std::endl;

    while (!stop) {
        // Receive a message from the client
        zmq::message_t request;
        socket.recv(request, zmq::recv_flags::none);
        std::string received_message(static_cast<char*>(request.data()), request.size());



#if 0
        std::string reply_message = "Reply from server: " + received_message;
        zmq::message_t reply(reply_message.size());
#else
        auto reply_message = std::string(parser(QString::fromLocal8Bit(received_message.c_str())).toLocal8Bit().data());
        zmq::message_t reply(reply_message.size());
#endif
        memcpy(reply.data(), reply_message.c_str(), reply_message.size());
        socket.send(reply, zmq::send_flags::none);
    }

    }catch(std::exception & e){
        qDebug() <<e.what();
    }

}


void MESParser::stopThread() {
    QMutexLocker locker(&mutex);
    stop = true;
    condition.wakeOne(); // 确保即使在等待时也能退出
}
