#include "pch.h"
#include "mainwindow.h"
#include <QApplication>
#include <QDir>
#include <QCommandLineParser>
#include <QPalette>
#include <QColor>
#include <Windows.h>
#include <QThreadPool>
#include "camera.h"
#include "cvalgrothim.h"
#include "machine.h"
#include "wrapmat.h"
#include <Windows.h>
#include <DbgHelp.h>
#include <tchar.h>
#include <qt_windows.h>
#include <QMessageBox>
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "dbghelp.lib")
#pragma comment(lib, "D:\\ThirdParty\\opencv\\build\\x64\\vc16\\lib\\opencv_world470.lib")
#pragma comment(lib, "D:\\ThirdParty\\halcon24\\halconcpp.lib")
//#pragma comment(lib,"../../third_party/DimensionCamera/DimensionCamera.lib")



void CheckMutex(){
#ifdef _WIN32
    //防止程序多开
    HANDLE m_hMutex  =  ::CreateMutexW(NULL, FALSE,  L"Author is SunKun DimX" );
    if  (GetLastError()  ==  ERROR_ALREADY_EXISTS)  {
        QMessageBox::warning(nullptr,QString::fromLocal8Bit("Error"),(QObject::tr("请勿多开程序!如果频繁出现，请重启电脑")));
        CloseHandle(m_hMutex);
        m_hMutex  =  NULL;
        exit(0);
    }
#else
        //unix system, by wrile a file for mutex
#endif
}


QString runCommand(const QString& command)
{
    QProcess process;
    process.start(command);
    process.waitForFinished();
    QByteArray output = process.readAll();
    QString outputString(output);
    return outputString.trimmed();
}

//using for check this file is ok or not
void CheckFileHash()
{
    //should check the hash value is same with ini file...
    QString command = "certutil -hashfile ./DimensionX.exe";
    QString output = runCommand(command);
    qDebug() << "hash code is :" << output;
}

void InitPrj(void)
{
    SetPrjS(CONFIG_PRJ_NAME,"Example");
}


//默认亮度 108
void InitSetting(void)
{
    SetSettingS(KEY_LEAK_CIRCLE_PERCENT(0),"0.1") ;

    for(int i = 0; i < 2; i++){
        SetSettingS(KEY_LEAK_CIRCLE_THRES(i),"220") ;
        SetSettingS(KEY_ISCHECKBIAS(i),"0") ;
        SetSettingS(KEY_LEDBIAS(i),"12") ;
        SetSettingS(KEY_LEAKAREA_THRES(i),"300") ;
        SetSettingS(KEY_LEAK_SKIP_COLUMNS(i),"") ;
        SetSettingS(KEY_LEAK_COLUMN_MAP(i),"") ;
        SetSettingS(KEY_V_LOWER(i),"60") ;
        SetSettingS(KEY_V_UPPER(i),"200") ;
    }
}


void InitHardware(){
}

class TaskInitHardware : public QRunnable
{
    // Q_OBJECT
public:
    TaskInitHardware(){ }
    virtual ~TaskInitHardware() override{}
    virtual void run() override
    {
        qDebug() << "do Task1 work:" << QThread::currentThreadId();
        Sleep(5000);
        qDebug() << "end Task1 work:" << QThread::currentThreadId();
        //   emit isRunEnd(0);
    }
#if 0
signals:
    void isRunEnd(int);
public slots:
    void cancel(){}
private:
    bool isEnd = false;
#endif
};


void PreInit()
{
    //init start
    CheckFileHash();
    CheckMutex();
    MSerials::InitPrjData(InitPrj);
    MSerials::InitSettingData(InitSetting, InitPrj);

    QDir dir;
    dir.mkdir("./DL");
    dir.mkdir("./data");
    Camera::Ins()->OpenGrabber();
    CvAlgrothim::Ins()->start();

    WrapMat::getClassesOK().clear();
    WrapMat::getClassesNG().clear();
    WrapMat::getClassesRecheck().clear();
}






void GetExceptionDescription(DWORD errCode,QString& err)
{
#if 0


#else
    //    errCode = 0xc0000005;
    LPTSTR lpMsgBuf = NULL;
    HMODULE Hand = LoadLibrary(TEXT("ntdll.dll"));
    FormatMessage(FORMAT_MESSAGE_ALLOCATE_BUFFER |
                      FORMAT_MESSAGE_IGNORE_INSERTS/*FORMAT_MESSAGE_FROM_SYSTEM*/|
                      FORMAT_MESSAGE_FROM_HMODULE,
                  Hand,
                  errCode,
                  MAKELANGID(LANG_NEUTRAL,SUBLANG_DEFAULT),
                  (LPTSTR)&lpMsgBuf,
                  0,NULL);
    err = QString::fromWCharArray( lpMsgBuf );
    qDebug()<<err;
    LocalFree(lpMsgBuf);
#endif
}


LONG ApplicationCrashHandler(EXCEPTION_POINTERS *pException){//程式异常捕获
    /*
      ***保存数据代码***
    */
    //创建 Dump 文件
    qDebug()<<"触发异常!";
    QString createPath = QCoreApplication::applicationDirPath()+"/Dumps";
    QDir dir;
    dir.mkpath(createPath);
    createPath=QString("%1/dump_%2.dmp").arg(createPath).arg(QDateTime::currentDateTime().toString("yyyy_MM_dd_hh_mm_ss_zzz"));
    std::wstring wlpstr = createPath.toStdWString();
    LPCWSTR lpcwStr = wlpstr.c_str();

    HANDLE hDumpFile = CreateFile(lpcwStr,
                                  GENERIC_WRITE,
                                  0,
                                  NULL,
                                  CREATE_ALWAYS,
                                  FILE_ATTRIBUTE_NORMAL,
                                  NULL);
    if( hDumpFile != INVALID_HANDLE_VALUE){
        //Dump信息
        MINIDUMP_EXCEPTION_INFORMATION dumpInfo;
        dumpInfo.ExceptionPointers = pException;
        dumpInfo.ThreadId = GetCurrentThreadId();
        dumpInfo.ClientPointers = FALSE;
        //写入Dump文件内容
        MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), hDumpFile, MiniDumpNormal, &dumpInfo, NULL, NULL);
        CloseHandle(hDumpFile);
    }
    //这里弹出一个错误对话框并退出程序
    EXCEPTION_RECORD* record = pException->ExceptionRecord;
    const quintptr exceptionAddress = reinterpret_cast<quintptr>(record->ExceptionAddress);
    QString errCode(QString::number(record->ExceptionCode,16));
    QString errAdr(QString::number(exceptionAddress,16));
    QString errstr;
    GetExceptionDescription(record->ExceptionCode,errstr);
    if(record->NumberParameters>0){
        if(record->ExceptionInformation[0]==0){
            errstr+="\r\n访问冲突,线程试图读取不可访问的数据";
        }else if(record->ExceptionInformation[0]==1){
            errstr+="\r\n访问冲突,线程尝试写入不可访问的地址";
        }
    }
    //QString ErrorInfo = "<FONT size=4><div><b>程式崩溃</b><br/></div>"+
    //                    QString("<div>错误代码：%1</div><div>错误地址：%2</div><div>具体原因：%3</div></FONT>").arg(errCode).arg(errAdr).arg(errstr);

    QString ErrorInfo = "程式崩溃"+
                        QString("错误代码：%1 错误地址：%2 具体原因：%3").arg(errCode).arg(errAdr).arg(errstr);

    QMessageBox::information(NULL, ErrorInfo, ErrorInfo);
    //QMessageBox::information(NULL,"程式崩溃","<FONT size=4><div><b>程式崩溃</b><br/></div>"+
     //                                           QString("<div>错误代码：%1</div><div>错误地址：%2</div><div>具体原因：%3</div></FONT>").arg(errCode).arg(errAdr).arg(errstr),
     //                     QMessageBox::Ok);
    return EXCEPTION_EXECUTE_HANDLER;
}


int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    
    // 设置暗色主题
    a.setStyle("Fusion");
    
    // 暗色主题调色板
    QPalette darkPalette;
    darkPalette.setColor(QPalette::Window, QColor(53, 53, 53));
    darkPalette.setColor(QPalette::WindowText, Qt::white);
    darkPalette.setColor(QPalette::Base, QColor(25, 25, 25));
    darkPalette.setColor(QPalette::AlternateBase, QColor(53, 53, 53));
    darkPalette.setColor(QPalette::ToolTipBase, Qt::white);
    darkPalette.setColor(QPalette::ToolTipText, Qt::white);
    darkPalette.setColor(QPalette::Text, Qt::white);
    darkPalette.setColor(QPalette::Button, QColor(53, 53, 53));
    darkPalette.setColor(QPalette::ButtonText, Qt::white);
    darkPalette.setColor(QPalette::BrightText, Qt::red);
    darkPalette.setColor(QPalette::Link, QColor(42, 130, 218));
    darkPalette.setColor(QPalette::Highlight, QColor(42, 130, 218));
    darkPalette.setColor(QPalette::HighlightedText, Qt::black);
    
    a.setPalette(darkPalette);
    
    // 设置暗色主题的样式表
    a.setStyleSheet("QToolTip { color: #ffffff; background-color: #2a82da; border: 1px solid white; }");
    
    SetUnhandledExceptionFilter((LPTOP_LEVEL_EXCEPTION_FILTER)ApplicationCrashHandler);//注冊异常捕获函数
    PreInit();
    MainWindow w;
    w.setWindowTitle("LED Checking Machine");
    return a.exec();
}

/*



*/
