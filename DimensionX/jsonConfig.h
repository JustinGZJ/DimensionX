#ifndef JSONCONFIG_H
#define JSONCONFIG_H

#include <iostream>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonValue>
#include <QFile>
#include <QDebug>
#include <QRegularExpression>
#include <QDir>
#include <functional>


/*
使用说明，参数分两种，一种是config的，保存项目名的，一种是setting的，是项目参数
config里仅仅保存当前项目名字

保存参数的目录路径是这样的
./conf/config.json
./conf/1x2/setting.json
./conf/2x3/setting.json

当从config.json读取到项目名字，则会从文件夹里读取项目数据
注意事项
A.应该判断项目名不含有 / ? * 等特殊不能作为文件夹名字的字符
B.应当判断不能存在的项目名字，比如 1x2 名字， 但是不存在 ./conf/1x2 文件夹
C.遍历项目名应该遍历.conf里的文件夹名字

1. 调用InitPrjData InitSettingData 读取项目项目名字和配置名字
MSerials::InitPrjData()
MSerials::InitSettingData()

2. 调用InitSettingData 读取配置文件，若不存在则初始化
SetSettingS(x,y) 设置当前值 例如 SetSettingS(KEY_CHECK_ROI_R1(0,0),"1");
GetSettingD(x) 读取值

3. 保存参数
如果要更换项目名字，直接调用
        MSerials::SaveSettingData("1x2")
会自动更改SetValueS(CONFIG_PRJ_NAME)并保存

如果不需要更换项目名,则直接调用
        MSerials::SaveSettingData()
不会更改项目名字






a example for init data


void InitPrj(void *p)
{
    SetPrjS(CONFIG_PRJ_NAME,"Example");
}

void InitSetting(void *p)
{
    SetSettingS(KEY_LEAK_CIRCLE_PERCENT,"0.1") ;
}

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    //init start
    MSerials::InitPrjData(InitPrj);
    MSerials::InitSettingData(InitSetting, InitPrj);
    //init end
    MainWindow w;
    w.show();
    return a.exec();
}

*/

#ifndef M_CONER_MARCO
#define M_CONER_MARCO

#define M_CONER_TOPLEFT 0
#define M_CONER_TOPRIGHT 1
#define M_CONER_BOTTOMLEFT 2
#define M_CONER_BOTTOMRIGHT 3

#endif


#define CONFIG_PRJ_NAME "PrjName"

#define KEY_CADFILE_PATH "FilePath"
#define KEY_OK_STR "OKSTRINGS"
#define KEY_REPEAT_STR "RECHECKSTRINGS"
#define KEY_EXPOSURE "EXPOSURE"

#define KEY_MODBUS_IP "ModbusIp"
#define KEY_MODBUS_PORT "ModbusPort"


#define KEY_IS_SAVE_IMAGE QString("IS_SAVE_IMAGE")
#define KEY_IS_CHECK_FROMSTART_IMAGE QString("IS_CHECKFROMSTART_IMAGE")

#define KEY_RECT1_R1(x) QString("ROIRECTR1_"+QString::number(x))
#define KEY_RECT1_C1(x) QString("ROIRECTC1_"+QString::number(x))
#define KEY_RECT1_R2(x) QString("ROIRECTR2_"+QString::number(x))
#define KEY_RECT1_C2(x) QString("ROIRECTC2_"+QString::number(x))

//对齐点 0 - 3 topleft topright bl br
#define KEY_ALIGN_CORNER(x)    QString("ALIGN_"+QString::number(x))
//检测从哪儿开始？
#define KEY_STARTFROM(x) QString("STARTFROM_" + QString::number(x))

//补偿点，记录好相机对齐点，然后记录下来
#define KEY_ALIGN_AXIS_X(x) QString("ALIGN_AXISX_"+QString::number(x))
#define KEY_ALIGN_AXIS_Y(x) QString("ALIGN_AXISY_"+QString::number(x))

#define KEY_MAPINFO(x) QString("MAP_INFO_"+QString::number(x))

#if 0
#define KEY_ALIGN_AXIS_XLT(x) QString("ALIGN_AXISX_"+QString::number(x))
#define KEY_ALIGN_AXIS_YLT(x) QString("ALIGN_AXISY_"+QString::number(x))

#define KEY_ALIGN_AXIS_XLB(x) QString("ALIGN_AXISX_"+QString::number(x))
#define KEY_ALIGN_AXIS_YLB(x) QString("ALIGN_AXISY_"+QString::number(x))

#define KEY_ALIGN_AXIS_XRT(x) QString("ALIGN_AXISX_"+QString::number(x))
#define KEY_ALIGN_AXIS_YRT(x) QString("ALIGN_AXISY_"+QString::number(x))

#define KEY_ALIGN_AXIS_XRB(x) QString("ALIGN_AXISX_"+QString::number(x))
#define KEY_ALIGN_AXIS_YRB(x) QString("ALIGN_AXISY_"+QString::number(x))
#endif

#define KEY_CAD_NAME(x) QString("CAD_FILE_"+QString::number(x))
#define KEY_RECHEKCTHRESHOLD(x) QString("RecheckThres_"+QString::number(x))


//检测色彩的，注意H是循环的
#define KEY_H_LOWER(x) QString("H_LOWER_" + QString::number(x))
#define KEY_H_UPPER(x) QString("H_UPPER_" + QString::number(x))
#define KEY_S_LOWER(x) QString("S_LOWER_" + QString::number(x))
#define KEY_S_UPPER(x) QString("S_UPPER_" + QString::number(x))
#define KEY_V_LOWER(x) QString("V_LOWER_" + QString::number(x))
#define KEY_V_UPPER(x) QString("V_UPPER_" + QString::number(x))

#define KEY_DXF_PATH(x) QString("DxfFilePath_"+QString::number(x))

#define KEY_CCT_LOWER(x) QString("CCT_LOWER_" + QString::number(x))
#define KEY_CCT_UPPER(x) QString("CCT_UPPER_" + QString::number(x))


#define KEY_PORT(x) QString("COMSEL_"+QString::number(x))
#define KEY_BAUND(x) QString("BAUDSEL_"+QString::number(x))
#define KEY_DATABIT(x) QString("DATABITSEL_"+QString::number(x))
#define KEY_PARITY(x) QString("PARITYSEL_"+QString::number(x))
#define KEY_STOPBIT(x) QString("STOPBITSEL_"+QString::number(x))

#define KEY_DC_VOLTAGE(x) QString("DC_VOLTAGE_"+QString::number(x))
#define KEY_DC_CURRENT(x) QString("DC_CURRENT_"+QString::number(x))


//检测漏光的相关参数
#define KEY_ISCHECKLEAK(x) QString("IS_CHECKLEAK_"+QString::number(x))
//检测led和透镜的偏心距离开关
#define KEY_ISCHECKBIAS(x) QString("IS_CHECKBIAS_"+QString::number(x))
//检测led和透镜的偏心距离
#define KEY_LEDBIAS(x) QString("LEAK_LEDBIAS_"+QString::number(x))
//检测漏光面积
#define KEY_LEAKAREA_THRES(x) QString("LEAK_LEDAREA_THRES_"+QString::number(x))
#define KEY_LEAK_SKIP_COLUMNS(x) QString("LEAK_SKIP_COLUMNS_"+QString::number(x))
#define KEY_LEAK_COLUMN_MAP(x) QString("LEAK_COLUMN_MAP_"+QString::number(x))
//检测的二值化值
#define KEY_LEAK_CIRCLE_THRES(x) QString("LEAK_CIRCLE_THRES_"+QString::number(x))
//灯珠的80%范围里检测，防止外围的检测成漏光
#define KEY_LEAK_CIRCLE_PERCENT(x) QString("LEAK_CIRCLE_PERCENT_"+QString::number(x))

#define KEY_RECHECK_LED(x) QString("RECHECK_LED_"+QString::number(x))


#define CONFIG_LANGUAGE "Language"


//保存的文件名字和路径
#define JSONDIR "./Conf"
#define JSONPRJFILE  "./Conf/config.json"
#define JSONPRJBAKFILE  "./Conf/config_bak.json"
#define JSONPRJBAKFILE2  "./Conf/config_bak2.json"

#ifndef SAVE_ALL_CONFIG
#define SAVE_ALL_CONFIG()  {\
MSerials::JSonConfig::getPrj()->writeFile(JSONPRJFILE);\
_sleep(50);\
MSerials::JSonConfig::getPrj()->writeFile(JSONPRJBAKFILE);\
_sleep(50);\
MSerials::JSonConfig::getPrj()->writeFile(JSONPRJBAKFILE2);\
}
#endif

#ifndef SAVE_ALL_CONFIG_LITE
#define SAVE_ALL_CONFIG_LITE()  {\
MSerials::JSonConfig::getPrj()->writeFile(JSONPRJFILE);\
_sleep(50);\
MSerials::JSonConfig::getPrj()->writeFile(JSONPRJBAKFILE);\
}
#endif

#define STR_CRC "CRC"

#ifndef SAVE_ALL_CONFIG
#define SAVE_ALL_CONFIG()  {\
JSONCONFIG->writeFile(JSONSAVEFILE);\
_sleep(50);\
JSONCONFIG->writeFile(JSONSAVEFILEBAK);\
}
#endif

#define SetPrjS(x,y)    MSerials::JSonConfig::getPrj()->SetValue(x,y)
#define GetPrjS(x)      MSerials::JSonConfig::getPrj()->GetValue(x).toString()
#define GetPrjD(x)      MSerials::JSonConfig::getPrj()->GetValue(x).toString().toDouble()
#define GetPrjI(x)      MSerials::JSonConfig::getPrj()->GetValue(x).toString().toInt()
#define PtrJsonPrj      MSerials::JSonConfig::getPrj()


//#define JsonClear()       MSerials::JSonConfig::getSetting()->clearJson()
#define SetSettingS(x,y)    MSerials::JSonConfig::getSetting()->SetValue(x,y)
#define GetSettingS(x)      MSerials::JSonConfig::getSetting()->GetValue(x).toString()
#define GetSettingD(x)      MSerials::JSonConfig::getSetting()->GetValue(x).toString().toDouble()
#define GetSettingI(x)      MSerials::JSonConfig::getSetting()->GetValue(x).toString().toInt()
#define PtrJsonSetting      MSerials::JSonConfig::getSetting()

typedef void (__stdcall* _InitParaFunction)();

namespace MSerials {

class JSonConfig
{
private:
    std::mutex mtx_WriteReadLock;
    QJsonObject json;
    QJsonDocument document;
    void setValue(QString Key, QString Value){
        if(!json.contains(Key)){
            json.insert(Key,Value);
        }
        else{
            json[Key] = Value;
        }
    }

    QJsonValue getValue(QString Key){
        return json.take(Key);
    }

public:
    std::function<void(int)> eventUpdate = nullptr;
    void UpdateData(int sel){
        if(nullptr != eventUpdate){
         eventUpdate(sel);
       }
    }

    JSonConfig(){
        document.setObject(json);
    }

    void setJsonClear(){
        json = QJsonObject();
    }
    int jsonSize(){
        return json.size();
    }
    template<typename T = JSonConfig>
    static T * getPrj()
    {
        static T * t = nullptr;
        static std::mutex mtx;
        if(nullptr == t){
            std::lock_guard<std::mutex> lck(mtx);
            if(nullptr == t){
                t = new T();
            }
        }
        return t;
    }

    template<typename T = JSonConfig>
    static T * getSetting()
    {
        static T * t = nullptr;
        static std::mutex mtx;
        if(nullptr == t){
            std::lock_guard<std::mutex> lck(mtx);
            if(nullptr == t){
                t = new T();
            }
        }
        return t;
    }
    /**
     * @brief  清空json文件
     */
    void clearJson()
    {
        setJsonClear();
    }
    void SetValue(QString Key , QString Value){
        setValue(Key,Value);
    }

    QJsonValue  GetValue(QString Key){
        return json[Key];
    }

    bool writeFile(QString FileName){
        setCrc();
        document.setObject(json);
        QByteArray byteArray = document.toJson(QJsonDocument::Compact);
        QString strJson(byteArray);
        QFile file(FileName);

        //            qDebug() <<"save file json foramat " <<strJson ;
        std::lock_guard<std::mutex> lck(mtx_WriteReadLock);
        //bug
        if(!file.open(QIODevice::WriteOnly | QIODevice::Text)){
            file.close();
            return false;
        }

        QTextStream in(&file);
        in<<strJson;
        file.close();
        return true;
    }

    bool readFile(QString FileName)
    {
        std::lock_guard<std::mutex> lck(mtx_WriteReadLock);
        try{
            bool isOK = false;
            {
                //qDebug() <<"start read file" << data.length();
                QFile file(FileName);
                isOK = file.open(QIODevice::ReadOnly);
                if(false == isOK)
                {
                    file.close();
                    return isOK;
                }
                QByteArray  data = file.readAll();
                QJsonParseError ParserError;
                QJsonDocument doc = QJsonDocument::fromJson(data, &ParserError);
                //qDebug() << ParserError.errorString();
                if(!doc.isObject())
                {
                    return false;
                }
                document = doc;
                json = document.object();
                file.close();
            }
            return isOK;
        }catch(std::exception & e)
        {
            (void)e;
            return false;
        }
    }


    void setCrc()
    {
        //checkValue
        double Sum = 0.0;
        double CrcValue = -1.0;
        for (auto & obj:json.keys())
        {

            switch (json[obj].type()) {
            case QJsonValue::Null:
                break;
            case QJsonValue::Double:
                if(STR_CRC == obj)
                {
                    CrcValue = obj.toDouble();
                }
                else
                {
                    Sum +=  json[obj].toDouble();
                }
                break;
            case QJsonValue::String:
                if(STR_CRC == obj)
                {
                    CrcValue = obj.toDouble();
                }
                else
                {
                    Sum += json[obj].toString().toDouble();
                }
                break;
            default:
                break;
            }
        }
        CrcValue = Sum;
        setValue(STR_CRC,QString::number(CrcValue,'f'));
    }

    bool isJsonValid()
    {
        //checkValue
        double Sum = 0.0;
        double CrcValue = -1.0;
        for (auto & obj:json.keys())
        {
            //     std::cout << obj.toLocal8Bit().data() <<std::endl;
            switch (json[obj].type())
            {
            case QJsonValue::Null:
                break;
            case QJsonValue::Double:
                if(STR_CRC == obj)
                {
                    CrcValue = json[obj].toDouble();
                }
                else
                {
                    Sum +=  json[obj].toDouble();
                }
                //std::cout << json[obj].toDouble() << std::endl;
                break;
            case QJsonValue::String:
                if(STR_CRC == obj)
                {
                    CrcValue = json[obj].toString().toDouble();
                }
                else
                {
                    Sum += json[obj].toString().toDouble();
                }
                //   std::cout << json[obj].toString().toLocal8Bit().data() << std::endl;
                break;
            default:
                break;
            }
        }

        if(abs(CrcValue - Sum)< 0.001)
        {
            return true;
        }
        else
        {
            return false;
        }

    }

};

static QString ConvertKey(QString Key, int num)
{
    Key += QString::number(num);
    return Key;
}

static QString ConvertKey(QString Key, size_t num)
{
    Key += QString::number(num);
    return Key;
}


static void ReInitPrjData()
{
#if 0
    SetValueS(CONFIG_PRJ_NAME,"Example");
    SetValueS(CONFIG_LANGUAGE,"0");
    SetValueS(KEY_MODBUS_IP,"192.168.1.11");

    for(int i = 0; i <2; i++)
    {
        SetValueS(KEY_RECT1_R1(i),"-1");
        SetValueS(KEY_RECT1_C1(i),"-1");
        SetValueS(KEY_RECT1_R2(i),"-1");
        SetValueS(KEY_RECT1_C2(i),"-1");
    }


    SetValueS(KEY_BAUND(0),"9600");
    SetValueS(KEY_PARITY(0),"None");
    SetValueS(KEY_DATABIT(0),"8");
    SetValueS(KEY_STOPBIT(0),"1");


    SetValueS(KEY_OK_STR,"");
    SetValueS(KEY_EXPOSURE,"100.0");
    SetValueS(KEY_MODBUS_PORT,"502");
    SetValueS(KEY_ALIGN_AXIS_XLT(0),"1300");
    SetValueS(KEY_ALIGN_AXIS_YLT(0),"56");
    SetValueS(KEY_ALIGN_AXIS_XLT(1),"1300");
    SetValueS(KEY_ALIGN_AXIS_YLT(1),"56");
    //右下角和右上角
    SetValueS(KEY_ALIGN(0),QString::number(M_CONER_BOTTOMRIGHT));
    SetValueS(KEY_ALIGN(1),QString::number(M_CONER_TOPRIGHT));

    SetValueS(KEY_STARTFROM(0),QString::number(M_CONER_BOTTOMLEFT));
    SetValueS(KEY_STARTFROM(1),QString::number(M_CONER_TOPLEFT));

#endif

}



static void ReInitSettingData()
{


    SetSettingS(KEY_DC_VOLTAGE(0),"12");
    SetSettingS(KEY_DC_CURRENT(0),"1.2");

    //默认参数让它都为-1
    for(int i = 0; i <2; i++)
    {

        SetSettingS(KEY_CCT_LOWER(i),"1000");
        SetSettingS(KEY_CCT_UPPER(i),"10000");

        SetSettingS(KEY_V_LOWER(i),"1");
        SetSettingS(KEY_V_UPPER(i),"255");

        SetSettingS(KEY_ISCHECKLEAK(i),"0");
        SetSettingS(KEY_ISCHECKBIAS(i),"0");
        SetSettingS(KEY_LEDBIAS(i),"32");
        SetSettingS(KEY_LEAKAREA_THRES(i),"300");
        SetSettingS(KEY_LEAK_SKIP_COLUMNS(i),"");
        SetSettingS(KEY_LEAK_COLUMN_MAP(i),"");
        SetSettingS(KEY_LEAK_CIRCLE_THRES(i),"200");
        SetSettingS(KEY_LEAK_CIRCLE_PERCENT(i),"0.8");

        SetSettingS(KEY_RECHEKCTHRESHOLD(i),"5");
    }
}



static void InitPrjData(_InitParaFunction _InitPrj = nullptr)
{
    QDir dirPrj(JSONDIR);
    if(!dirPrj.exists()){
        QDir dir;
        dir.mkdir(JSONDIR);
    }

    JSonConfig::getPrj()->readFile(JSONPRJFILE);
    if(JSonConfig::getPrj()->isJsonValid()){
        if(GetPrjS(CONFIG_PRJ_NAME).length() < 1)
        {
            SetPrjS(CONFIG_PRJ_NAME,"example");
            if(nullptr != _InitPrj){
                _InitPrj();
                SAVE_ALL_CONFIG_LITE();
            }
            QDir d;
            d.mkdir("./Conf/example");
        }
        return;
    }

    JSonConfig::getPrj()->readFile(JSONPRJBAKFILE);
    if(JSonConfig::getPrj()->isJsonValid()){
        if(GetPrjS(CONFIG_PRJ_NAME).length() < 1){
            SetPrjS(CONFIG_PRJ_NAME,"example");
            if(nullptr != _InitPrj){
                _InitPrj();
                SAVE_ALL_CONFIG_LITE();
            }
            QDir d;
            d.mkdir("./Conf/example");
        }
        else{
            JSonConfig::getPrj()->writeFile(JSONPRJFILE);
        }
        return;
    }


    JSonConfig::getPrj()->readFile(JSONPRJBAKFILE2);
    if(JSonConfig::getPrj()->isJsonValid()){
        if(GetPrjS(CONFIG_PRJ_NAME).length() < 1){
            SetPrjS(CONFIG_PRJ_NAME,"example");
            if(nullptr != _InitPrj){
                _InitPrj();
                SAVE_ALL_CONFIG();
            }
            QDir d;
            d.mkdir("./Conf/example");
        }
        else{
            JSonConfig::getPrj()->writeFile(JSONPRJFILE);
            JSonConfig::getPrj()->writeFile(JSONPRJBAKFILE);
        }
        return;
    }


    if(nullptr != _InitPrj){

        SetPrjS(CONFIG_PRJ_NAME,"example");
        _InitPrj();
        SAVE_ALL_CONFIG();
    }
    QDir d;
    d.mkdir("./Conf/example");
}

static void InitSettingData(_InitParaFunction _InitSetting = nullptr, _InitParaFunction _InitPrj = nullptr)
{
    {
        QDir dirPrj(JSONDIR);
        if(!dirPrj.exists()){
            QDir dir;
            dir.mkdir(JSONDIR);
        }
    }

    //应该检测文件夹名字是否合法
    auto PrjName = GetPrjS(CONFIG_PRJ_NAME);
    if(PrjName.length() < 1)
    {
        if(nullptr != _InitPrj){
            _InitPrj();
            SAVE_ALL_CONFIG();
        }
    }

    auto SettingDir = JSONDIR + QString("/") + PrjName; // + "/" + "setting.json";
    auto SettingFile = JSONDIR + QString("/") + PrjName + "/" + "setting.json";
    auto SettingFileBak = JSONDIR + QString("/") + PrjName + "/" + "setting_bak.json";
    auto SettingFileBak2 = JSONDIR + QString("/") + PrjName + "/" + "setting_bak2.json";
    {
        QDir dirPrj(SettingDir);
        if(!dirPrj.exists()){
            QDir dir;
            dir.mkdir(SettingDir);
        }

        JSonConfig::getSetting()->readFile(SettingFile);
        if(JSonConfig::getSetting()->isJsonValid()){
            return;
        }

        JSonConfig::getSetting()->readFile(SettingFileBak);
        if(JSonConfig::getSetting()->isJsonValid()){
            return;
        }

        JSonConfig::getSetting()->readFile(SettingFileBak2);
        if(JSonConfig::getSetting()->isJsonValid()){
            return;
        }


        if(nullptr != _InitPrj){
            _InitPrj();
            SAVE_ALL_CONFIG();
        }

        if(nullptr != _InitSetting){
            _InitSetting();
            JSonConfig::getSetting()->writeFile(SettingFile);
            JSonConfig::getSetting()->writeFile(SettingFileBak);
            JSonConfig::getSetting()->writeFile(SettingFileBak2);
        }
    }
}
/**
* @brief 保存ROI
**/
// static void SaveSettingROI(QString _PrjName = QString()){
//     QString PrjDir = GetPrjS(CONFIG_PRJ_NAME);
//     QString SettingDir;
//     QString SettingFile;
//     QString SettingFileBak;
//     QString SettingFileBak2;

//     QDir dir;
//     dir.mkdir(JSONDIR);

//     if(_PrjName.length() < 1)
//     {
//         if(PrjDir.length() < 1)
//         {
//             ReInitPrjData();
//             SAVE_ALL_CONFIG();
//         }
//         PrjDir = GetPrjS(CONFIG_PRJ_NAME);
//     }
//     else
//     {
//         SetPrjS(CONFIG_PRJ_NAME, _PrjName);
//         PrjDir = _PrjName;
//         SAVE_ALL_CONFIG();
//     }
//     SettingDir = JSONDIR + QString("/") + PrjDir; // + "/setting.json";
//     SettingFile = JSONDIR + QString("/") + PrjDir + "/setting.json";
//     SettingFileBak = JSONDIR + QString("/") + PrjDir + "/setting_bak.json";
//     SettingFileBak2 = JSONDIR + QString("/") + PrjDir + "/" + "setting_bak2.json";

//     QDir prjDir;
//     prjDir.mkdir(SettingDir);

//     JSonConfig::getSetting()->writeFile(SettingFile);
//     _sleep(100);
//     JSonConfig::getSetting()->writeFile(SettingFileBak);
//     _sleep(100);
//     JSonConfig::getSetting()->writeFile(SettingFileBak2);
// }

static void SaveSettingData(QString _PrjName = QString()){
    QString PrjDir = GetPrjS(CONFIG_PRJ_NAME);
    QString SettingDir;
    QString SettingFile;
    QString SettingFileBak;
    QString SettingFileBak2;

    QDir dir;
    dir.mkdir(JSONDIR);

    if(_PrjName.length() < 1)
    {
        if(PrjDir.length() < 1)
        {
            ReInitPrjData();
            SAVE_ALL_CONFIG();
        }
        PrjDir = GetPrjS(CONFIG_PRJ_NAME);
    }
    else
    {
        SetPrjS(CONFIG_PRJ_NAME, _PrjName);
        PrjDir = _PrjName;
        SAVE_ALL_CONFIG();
    }
    SettingDir = JSONDIR + QString("/") + PrjDir; // + "/setting.json";
    SettingFile = JSONDIR + QString("/") + PrjDir + "/setting.json";
    SettingFileBak = JSONDIR + QString("/") + PrjDir + "/setting_bak.json";
    SettingFileBak2 = JSONDIR + QString("/") + PrjDir + "/setting_bak2.json";

    QDir prjDir;
    prjDir.mkdir(SettingDir);

    JSonConfig::getSetting()->writeFile(SettingFile);
    _sleep(100);
    JSonConfig::getSetting()->writeFile(SettingFileBak);
    _sleep(100);
    JSonConfig::getSetting()->writeFile(SettingFileBak2);
}

}



#endif // JSONCONFIG_H

