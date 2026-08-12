#include "pch.h"
#include "machine.h"
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "graphicsitem.h"
#include "formdxflayout.h"
#include <camera.h>
#include "formhistory.h"
#include "cvalgrothim.h"
#include "machine.h"
#include "./widgets/formmotionlayout.h"
#include "./widgets/formsettinglayout.h"
#include "./widgets/formcameralayout.h"
#include "./widgets/forminspectlayout.h"
#include "dialogdxffileparameter.h"
#include "threadsaveimage.h"
#include "dialogvalidpassword.h"
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QTextStream>
#include <QStringConverter>
#include <cstdint>
#include <cstring>
const QString Pwd = "778899";

namespace {
constexpr int LogRetentionDays = 7;

void removeExpiredLogFiles()
{
    const QString logsRoot = QDir(QCoreApplication::applicationDirPath()).filePath("logs");
    if(!QDir(logsRoot).exists()){
        return;
    }

    const QDateTime expirationTime = QDateTime::currentDateTime().addDays(-LogRetentionDays);
    QDirIterator logFileIterator(logsRoot, QDir::Files | QDir::NoSymLinks,
                                 QDirIterator::Subdirectories);
    while(logFileIterator.hasNext()){
        logFileIterator.next();
        const QFileInfo logFileInfo = logFileIterator.fileInfo();
        if(logFileInfo.lastModified() < expirationTime){
            QFile::remove(logFileInfo.absoluteFilePath());
        }
    }
}
}

/*
bug 去掉

                        if(settingLa、yout->getRecheckState(CamIdx)){
                            if(!isSaveImage){
                                result = WrapMat::RESULT::NG;
                            }
                        }


RECHECK_MAX 应该调低

算法检测需要修改

*/


/*
界面类似 qt或者vsc，左侧为活动栏，然后就是控制菜单等,
ToolBar    DockWiget

page 0 welcome
page 1 show effection
page 2 show cad
page 3 show statics



*/

// 图片保存模式：0=不保存，1=仅保存NG，2=保存所有
int isSaveImage = 1;
ThreadSaveImage saveImage;


const int ToolBarWidth = 64;
const int DockWidgetWidth = 150;


void MainWindow::changePage(int pageIndex)
{
    (void)pageIndex;
    stackWidget->setCurrentIndex(pageIndex);

}

void MainWindow::InitToolBar()
{
    QToolBar * tools = new QToolBar("Tools");
    addToolBar(Qt::LeftToolBarArea, tools);

    static int pageIdx=0;
    QPushButton * buttonWelcome = new QPushButton("显示结果\nResult");
    buttonWelcome->setFixedSize(ToolBarWidth,ToolBarWidth);
    connect(buttonWelcome,&QPushButton::clicked,[=](){
        changePage(0);
    });
    tools->addWidget(buttonWelcome);

    QPushButton * buttonShowResult = new QPushButton("图像显示\nImage");
    buttonShowResult->setFixedSize(ToolBarWidth,ToolBarWidth);
    connect(buttonShowResult,&QPushButton::clicked,[=](){
        changePage(1);
    });
    tools->addWidget(buttonShowResult);

    {
        QPushButton * button = new QPushButton("设置\nSet");
        button->setFixedSize(ToolBarWidth,ToolBarWidth);
        connect(button,&QPushButton::clicked,[=](){
            changePage(2);
        });
        tools->addWidget(button);
    }

    //statistic
#if 0
    {
        QPushButton * button = new QPushButton("inspect");
        button->setFixedSize(ToolBarWidth,ToolBarWidth);
        connect(button,&QPushButton::clicked,[=](){
            changePage(3);
        });
        tools->addWidget(button);
    }
#endif

    tools->addSeparator();
    {
        QPushButton * button = new QPushButton("通道1对齐\nSet CH1\nAligment");
        button->setFixedSize(ToolBarWidth,ToolBarWidth);
        connect(button,&QPushButton::clicked,[=](){
            {
                QString PassWord;
                DialogValidPassWord dlg(&PassWord);
                dlg.setModal(true);
                dlg.show();
                dlg.exec();
                if(Pwd != PassWord){
                    return;
                }
            }
            int mapIdx = 0 ;
            DialogDxfFileParameter dlg(mapIdx);
            dlg.cb_updatePath =  [this](int mapIdx){dxflayout->formDxfFile->updatePath(mapIdx);};
            dlg.setModal(true);
            dlg.show();
            dlg.exec();
        });
        tools->addWidget(button);
    }
    {
        QPushButton * button = new QPushButton("通道2对齐\nSet CH2\nAligment");
        button->setFixedSize(ToolBarWidth,ToolBarWidth);
        connect(button,&QPushButton::clicked,[=](){
            {
                QString PassWord;
                DialogValidPassWord dlg(&PassWord);
                dlg.setModal(true);
                dlg.show();
                dlg.exec();
                if(Pwd != PassWord){
                    return;
                }
            }
            int mapIdx = 1 ;
            DialogDxfFileParameter dlg(mapIdx);
            dlg.cb_updatePath =  [this](int mapIdx){dxflayout->formDxfFile->updatePath(mapIdx);};
            dlg.setModal(true);
            dlg.show();
            dlg.exec();
        });
        tools->addWidget(button);
    }
    tools->setFixedWidth(ToolBarWidth);
}


void MainWindow::EShell(QString program){
    QProcess *process = new QProcess(this);
    process->start(program);
    QObject::connect(process, &QProcess::finished, [=](int exitCode, QProcess::ExitStatus exitStatus) {
        process->deleteLater();
    });
}


void MainWindow::closeEvent(QCloseEvent *event){
    QMessageBox::StandardButton button = QMessageBox::question(this, ("Warning"),
                                                               tr("是否结束操作退出?"),
                                                               QMessageBox::Yes | QMessageBox::No);

    if (button == QMessageBox::No) {
        event->ignore();  //忽略退出信号，程序继续运行
    }
    else if (button == QMessageBox::Yes) {
        event->accept();  //接受退出信号，程序退出
    }
}

MainWindow *pMainWin = nullptr;
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    pMainWin = this;
    removeExpiredLogFiles();
    //init tool bar
    //the fill by myself


   // system("taskkill /f /im MESWrap.exe");
   // EShell("MESWrap.exe");
    showMaximized();


    //init stacked widget and show everything here
    auto cWidget = new QWidget();
    stackLayout = new QGridLayout(cWidget);

    stackWidget = std::make_unique<QStackedWidget>();

    stackLayout->addWidget(stackWidget.get(),0,0,1,1);
    stackLayout->addWidget(FormHistory::Ins(),1,0,1,1);
    FormHistory::Ins()->setFixedHeight(160);
    setCentralWidget(cWidget);
    //dxf display
    dxflayout = new FormdxfLayout();
    stackWidget->insertWidget(0,dxflayout);
    //ctrl display
    static auto flayoutCam  = new FormCameraLayout();
    {
        flayoutCam->Init();
        stackWidget->insertWidget(1,flayoutCam);
        //相机触发拍照
        for(int idx = 0; idx < 2;  idx++){
            const int i = idx;
#if 0
            //bug if not const
            connect(&Machine::Ins()->threadCamera[i], &ThreadCamera::eventSnap,[=](WrapMat wMat){
                wMat.CameraIndex = i;
                //选择性的知道拍出来的照片是给显示的还是处理的
                if("Display" == wMat.SnapDestination){
                    // flayout->DispImage(wMat,wMat.CameraIndex, false);
                    wMat.SnapIndex = -1;
                    CvAlgrothim::Ins()->addMat(wMat);
                }
                else{
                    CvAlgrothim::Ins()->addMat(wMat);
                }
            });
#endif
            Machine::Ins()->threadCamera[i].CameraIndex = i;
            Machine::Ins()->threadCamera[i].start();
            Machine::Ins()->threadCamera[i].setPriority(QThread::Priority::TimeCriticalPriority);
        }

        timerUpdateResult.setInterval(15);
        //其实这里也是一个bug，因为跨线程了，导致最后一个可能无法完成检测和复检
        connect(&timerUpdateResult, &QTimer::timeout, [=](){
            WrapMat wMat;
            while(CvAlgrothim::Ins()->tryTakeResult(wMat)){
                auto CamIdx = wMat.CameraIndex;
                CHECK_MAPIDX(CamIdx);
                try{
                    //更适合在 cv Run里刷新，
                    flayoutCam->FlushDisplay(CamIdx);
                   // wMat.WinHandle().at(wMat.CameraIndex)->FlushBuffer();
                    //ng就不需要复检了, recheck 添加到复检里
                    int result = WrapMat::RESULT::OK;

                    //a

                    auto &sortedItems = dxflayout->formDxfFile->getCanvas(CamIdx)->SortedItem;
                    const bool hasMappedItem = wMat.SnapIndex >= 0
                                               && wMat.SnapIndex < static_cast<int>(sortedItems.size());

                    if(!HAS_MASK(wMat.Result, WrapMat::RESULT::RECHECK)){
                            if(hasMappedItem){
                                    auto item = sortedItems.at(wMat.SnapIndex);
                                    auto cct = item->data(USERINFO_CCT).toInt();
                                    auto sigma = item->data(USERINFO_CCT_OFFSET).toInt();
                                    double cctResult = 0;
                                    try{
                                            //经过排序，无法
                                            cctResult = wMat.Infos.at(0).CCT;
                                    }
                                    catch(std::exception & e){
                                            FormHistory::Ins()->addInfo(tr("Error index of check, maybe led not found, CCT 检测色温索引异常,可能没有检测到灯珠"));
                                    }

                                    auto lower = cct - sigma;
                                    auto upper = cct + sigma;
                                    bool isOK = true;
                                    if((cctResult > 0.1)){
                                            if(cctResult > upper){
                                                    isOK = false;
                                                    wMat.ResultStr = tr("CorrelatedColorTemperature Error 色温偏高:") + QString::number((int)cctResult);
                                                    WrapMat::CameraResults().at(CamIdx) |= WrapMat::RESULT::NG;
                                                    result =WrapMat::RESULT::NG;
                                            }else if(cctResult < lower){
                                                    isOK = false;
                                                    wMat.ResultStr = tr("CorrelatedColorTemperature Error 色温偏低:") + QString::number((int)cctResult);
                                                    WrapMat::CameraResults().at(CamIdx) |= WrapMat::RESULT::NG;
                                                    result =WrapMat::RESULT::NG;
                                            }
                    }
                            }
                    }

                    if(HAS_MASK(wMat.Result, WrapMat::RESULT::NG)){
                        result =WrapMat::RESULT::NG;
                        WrapMat::CameraResults().at(CamIdx) |= WrapMat::RESULT::NG;
                        // 模式1(仅NG)或模式2(所有)都保存NG图片
                        if(isSaveImage >= 1){
                            saveImage.addMat(wMat);
                        }
                    }
                    else if(HAS_MASK(wMat.Result, WrapMat::RESULT::RECHECK)){
                        //进行复检
                        if(hasMappedItem){
                            auto item = sortedItems.at(wMat.SnapIndex);
                            float x = item->data(USERINFO_POINTXOFFSET).toFloat();
                            float y = item->data(USERINFO_POINTYOFFSET).toFloat();
                            if(wMat.isRecheckImage){
                                if(false == DebugMode){
                                    WrapMat::CameraResults().at(CamIdx) |= WrapMat::RESULT::NG;
                                    result = WrapMat::RESULT::NG;
                                }
                            }
                            else if(wMat.isNeedCheck){
                                settingLayout->AppendRecheckData(Machine::CheckPoint(x,y,1 + wMat.SnapIndex), CamIdx);
                                result = WrapMat::RESULT::RECHECK;
                            }
                            //bug
                            if(settingLayout->RecheckDataSize(CamIdx) > RECHECK_MAX){
                                //正解
                                WrapMat::CameraResults().at(CamIdx) |= WrapMat::RESULT::NG;
                                result =WrapMat::RESULT::NG;
                            }
                        }
                    }
                    else if(HAS_MASK(wMat.Result, WrapMat::RESULT::OK)){
                        // 仅模式2(保存所有)时保存OK图片
                        if(isSaveImage == 2){
                            saveImage.addMat(wMat);
                        }
                    }
                    if(hasMappedItem){
                        dxflayout->formDxfFile->setItemResult(wMat.SnapIndex,result,wMat.CameraIndex, wMat.ResultStr);
                    }
                    //结果
                }catch(std::exception & e)
                {

                }
            }
        });
        timerUpdateResult.start();

        //因为来自另一个线程的，所以不允许界面里更新
        //所以 连图像都要进行拷贝，否则可能异常
        // connect(CvAlgrothim::Ins(), &CvAlgrothim::dxfCheckResult,[=](const WrapMat  wMat){
        //         std::lock_guard<std::mutex> lck(mtx_listWrapMat);
        //         listWrapMat.push_back(wMat);
        // });
    }

    settingLayout  = new FormSettingLayout();
    stackWidget->insertWidget(2,settingLayout);

    //bug?
    connect(dxflayout->formDxfFile, &FormDxfFile::updatePathData, [=](std::vector<QAbstractGraphicsShapeItem*> path, int mapIdx)
            {
        Machine::Ins()->isUpdatePath[mapIdx] = 0;

        std::vector<Machine::CheckPoint> Data;
        int idx = 1;
        for(auto & d: dxflayout->formDxfFile->getCanvas(mapIdx)->SortedItem){
            float x = d->data(USERINFO_POINTXOFFSET).toFloat();
            float y = d->data(USERINFO_POINTYOFFSET).toFloat();
            Data.push_back(Machine::CheckPoint(x, y, idx++));
        }
        settingLayout->UpdateSortData(Data,mapIdx);

        if(!Data.empty()){
            const float tolerance = 3.0f;
            QStringList columnMap;
            int column = 0;
            float prevX = Data.front().x;
            for(const auto & pt : Data){
                if(std::abs(pt.x - prevX) > tolerance){
                    column++;
                    prevX = pt.x;
                }
                columnMap << QString::number(column);
            }
            SetSettingS(KEY_LEAK_COLUMN_MAP(mapIdx), columnMap.join(","));

            // Color skipped column items pink on the DXF canvas
            QStringList skipColumns = GetSettingS(KEY_LEAK_SKIP_COLUMNS(mapIdx)).split(",", Qt::SkipEmptyParts);
            if(!skipColumns.isEmpty()){
                auto & sortedItems = dxflayout->formDxfFile->getCanvas(mapIdx)->SortedItem;
                for(int i = 0; i < sortedItems.size() && i < columnMap.size(); ++i){
                    int itemColumn = columnMap.at(i).toInt();
                    int itemColumnOneBased = itemColumn + 1;
                    for(const QString &sc : skipColumns){
                        bool ok = false;
                        int skipCol = sc.trimmed().toInt(&ok);
                        if(!ok) continue;
                        if(skipCol == itemColumn || skipCol == itemColumnOneBased){
                            auto qitem = reinterpret_cast<QAbstractGraphicsShapeItem*>(sortedItems.at(i));
                            qitem->setBrush(QBrush(QColor(255, 0, 255))); // magenta/pink
                            break;
                        }
                    }
                }
            }
        }

        if(!settingLayout->isConnectedPLC()){
            return;
        }
        const QRectF pathOuter = dxflayout->formDxfFile->getOuter(mapIdx);
        float width = pathOuter.width();
        float height = pathOuter.height();
        short count = path.size();
        int rows = 0;
        int cols = 0;

        int DataAdd = PLCCH1DATAADD;
        int InfoAdd = PLCCH1INFOADD;
        if(0 != mapIdx){
            DataAdd = PLCCH2DATAADD;
            InfoAdd = PLCCH2INFOADD;
        }

        const int channelNumber = mapIdx + 1;
        const QString logsRoot = QDir(QCoreApplication::applicationDirPath()).filePath("logs");
        const QString logDirectory = QDir(logsRoot).filePath("plc");
        const bool logDirectoryReady = QDir().mkpath(logDirectory);
        removeExpiredLogFiles();

        const QDateTime uploadTime = QDateTime::currentDateTime();
        const QString detailLogPath = QDir(logDirectory).absoluteFilePath(
            "path_write_" + uploadTime.toString("yyyyMMdd") + ".log");
        QFile detailLogFile(detailLogPath);
        const bool detailLogOpened = logDirectoryReady
                                     && detailLogFile.open(QIODevice::WriteOnly
                                                           | QIODevice::Append
                                                           | QIODevice::Text);
        QTextStream detailLogStream(&detailLogFile);
        detailLogStream.setEncoding(QStringConverter::Utf8);

        auto showPathWriteStatus = [](const QString &status){
            qInfo().noquote() << status;
            FormHistory::Ins()->addInfo(status);
        };

        if(detailLogOpened){
            detailLogStream
                << QString("[%1] [PathWrite] BEGIN CH=%2 Base=D%3 Points=%4 Words=%5\n")
                       .arg(uploadTime.toString("yyyy-MM-dd HH:mm:ss.zzz"))
                       .arg(channelNumber)
                       .arg(DataAdd)
                       .arg(path.size())
                       .arg(path.size() * 4);
        }else{
            showPathWriteStatus(
                QString("[PathWrite] CH=%1 DetailLogOpenFailed=%2")
                    .arg(channelNumber)
                    .arg(QDir::toNativeSeparators(detailLogPath)));
        }

        const float compensateX = static_cast<float>(GetSettingD(KEY_ALIGN_AXIS_X(mapIdx)));
        const float compensateY = static_cast<float>(GetSettingD(KEY_ALIGN_AXIS_Y(mapIdx)));
        double baseOffsetX = 0.0;
        double baseOffsetY = 0.0;
        switch(GetPrjI(KEY_ALIGN_CORNER(mapIdx))){
        case 0:
            baseOffsetX = pathOuter.topLeft().x();
            baseOffsetY = -pathOuter.topLeft().y();
            break;
        case 1:
            baseOffsetX = pathOuter.topRight().x();
            baseOffsetY = -pathOuter.topRight().y();
            break;
        case 2:
            baseOffsetX = pathOuter.bottomLeft().x();
            baseOffsetY = -pathOuter.bottomLeft().y();
            break;
        case 3:
            baseOffsetX = pathOuter.bottomRight().x();
            baseOffsetY = -pathOuter.bottomRight().y();
            break;
        default:
            break;
        }
        std::vector<unsigned short> Datas;
        int LenToSend = 0;
        int reDataAdd = DataAdd;
        int pointNumber = 0;
        int batchFirstPoint = 1;
        int batchCount = 0;

        auto appendFloatWords = [&Datas](float value){
            std::uint32_t bits = 0;
            static_assert(sizeof(bits) == sizeof(value));
            std::memcpy(&bits, &value, sizeof(bits));
            Datas.push_back(static_cast<unsigned short>(bits & 0xFFFFu));
            Datas.push_back(static_cast<unsigned short>((bits >> 16) & 0xFFFFu));
        };

        auto sendPathBatch = [&](){
            if(Datas.empty()){
                return;
            }

            const int batchAddress = reDataAdd;
            const int batchWords = static_cast<int>(Datas.size());
            if(detailLogOpened){
                detailLogStream.flush();
            }
            settingLayout->sendPLCData(Datas, batchAddress);
            ++batchCount;

            const QString batchStatus =
                QString("[PathWrite] CH=%1 State=Queued Address=D%2-D%3 Points=%4-%5 Words=%6")
                    .arg(channelNumber)
                    .arg(batchAddress)
                    .arg(batchAddress + batchWords - 1)
                    .arg(batchFirstPoint)
                    .arg(pointNumber)
                    .arg(batchWords);
            showPathWriteStatus(batchStatus);
            if(detailLogOpened){
                detailLogStream << batchStatus << '\n';
            }

            reDataAdd += batchWords;
            LenToSend = 0;
            Datas.clear();
            batchFirstPoint = pointNumber + 1;
        };

        for(auto & p : path)    {
            //算法重新计算就可以了
            ++pointNumber;
            const float rawX = static_cast<float>(p->data(USERINFO_POINTX).toDouble());
            const float rawY = static_cast<float>(p->data(USERINFO_POINTY).toDouble());
            const float px = static_cast<float>(p->data(USERINFO_POINTXOFFSET).toDouble());
            const float py = static_cast<float>(p->data(USERINFO_POINTYOFFSET).toDouble());
            const int pointAddress = DataAdd + (pointNumber - 1) * 4;

            appendFloatWords(px);
            appendFloatWords(py);
            LenToSend += 4;

            if(detailLogOpened){
                detailLogStream
                    << QString::fromUtf16(u"[%1] [PathWrite] CH=%2 Point=%3 Address=D%4-D%5 "
                                          "X: \u539f\u59cbDXF\u5750\u6807(%6) + \u5bf9\u9f50\u8865\u507f(%7) - \u57fa\u51c6\u504f\u79fb(%8) = \u6700\u7ec8\u53d1\u9001\u5750\u6807(%9); "
                                          "Y: \u539f\u59cbDXF\u5750\u6807(%10) + \u5bf9\u9f50\u8865\u507f(%11) - \u57fa\u51c6\u504f\u79fb(%12) = \u6700\u7ec8\u53d1\u9001\u5750\u6807(%13)\n")
                           .arg(uploadTime.toString("yyyy-MM-dd HH:mm:ss.zzz"))
                           .arg(channelNumber)
                           .arg(pointNumber)
                           .arg(pointAddress)
                           .arg(pointAddress + 3)
                           .arg(rawX, 0, 'f', 6)
                           .arg(compensateX, 0, 'f', 6)
                           .arg(baseOffsetX, 0, 'f', 6)
                           .arg(px, 0, 'f', 6)
                           .arg(rawY, 0, 'f', 6)
                           .arg(compensateY, 0, 'f', 6)
                           .arg(baseOffsetY, 0, 'f', 6)
                           .arg(py, 0, 'f', 6);
            }
            //报文不可过长
            if(LenToSend >= 300){
                sendPathBatch();
            }
            if(0==cols){
                cols = p->data(USERINFO_COLS).toInt();
            }
            if(0==rows){
                rows = p->data(USERINFO_ROWS).toInt();
            }
        }

        sendPathBatch();

        std::vector<unsigned short> readData(2);
        settingLayout->sendPLCData(readData,DataAdd,PLC_READ);

        const QString allQueuedStatus =
            QString("[PathWrite] CH=%1 State=AllQueued Base=D%2 Points=%3 Words=%4 Batches=%5 DetailLog=%6")
                .arg(channelNumber)
                .arg(DataAdd)
                .arg(pointNumber)
                .arg(pointNumber * 4)
                .arg(batchCount)
                .arg(QDir::toNativeSeparators(detailLogPath));
        showPathWriteStatus(allQueuedStatus);
        if(detailLogOpened){
            detailLogStream << allQueuedStatus << '\n'
                            << QString("[%1] [PathWrite] END CH=%2\n")
                                   .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss.zzz"))
                                   .arg(channelNumber);
            detailLogStream.flush();
        }

        Datas.clear();
        //高度
        //4600
        int Value = (int)100*width;
        Datas.push_back((unsigned short)(Value >> 0) & 0xFFFF);
        Datas.push_back((unsigned short)(Value >> 16) & 0xFFFF);
        //4602
        Datas.push_back(cols);
        // Datas.push_back(0);
        //宽度
        Value = (int)100*height;
        //4603
        Datas.push_back((short)(Value >> 0) & 0xFFFF);
        Datas.push_back((short)(Value >> 16) & 0xFFFF);
        //4605
        Datas.push_back(rows);
        //4606
        //不良品
        Datas.push_back(0);
        //数量
        //4607
        Datas.push_back(count);
        Datas.push_back(0);
        //?
        settingLayout->sendPLCData(Datas,InfoAdd);
    }
            );

    connect(settingLayout, &FormSettingLayout::changeProject,[=](QStringList names, QString Name){
        dxflayout->formDxfFile->ctrlPannel->UpdateProjectSelection(names,Name);
        PtrJsonSetting->UpdateData(1);
    });

    stackWidget->setCurrentIndex(0);

    //异步线程，不能调用界面
    getMESParser()->registerProject(dxflayout->formDxfFile->ctrlPannel->getProjectComboBox());
    connect(getMESParser(), &MESParser::changeProject, [=](int Sel,QString Name){
        std::lock_guard<std::mutex> lck(mtxCmd);
        commandList.push_back(std::pair<int,QString>(Sel,Name));
       // dxflayout->formDxfFile->ctrlPannel->UpdateProjectWithName(Name);
#if 0
        dxflayout->formDxfFile->StopTimer();
        SetPrjS(CONFIG_PRJ_NAME,Name);
        SAVE_ALL_CONFIG();
        MSerials::InitSettingData();
        //通知切换项目时候所有的数据需要更新
        settingLayout->switchParameter();
        InitLoadDxf();
        PtrJsonSetting->UpdateData(2);
        dxflayout->formDxfFile->startTimer();
        qDebug() << "切换项目 " << Name;
#endif
    });
    getMESParser()->start();

    modbusServer.start();
    connect(&modbusServer, &ModbusTCPServer::changeValue,[=](int area, int address, int len){

    });
    //要从这里进行保存图片
    //显示结果给dxf颜色
    saveImage.start();

    InitToolBar();
    //延迟初始化使用，最大化后再载入就正确了
    static bool isInitOnce = true;
    static QTimer timer;
    timer.setInterval(100);
    connect(&timer, &QTimer::timeout, [=](){
        if(isInitOnce){
            isInitOnce = false;
            DelayInit();
        }else if(!commandList.empty()){
            auto d = commandList.front();
            switch(d.first){
            case CHANGE_PROJECT:
                dxflayout->formDxfFile->ctrlPannel->UpdateProjectWithName(d.second);
              //  dxflayout->formDxfFile->ctrlPannel-
                break;
            case ADD_NEW_PROJECT:
            {
                QStringList names;// = settingLayout->UpdateProject();
                auto na = settingLayout->UpdateProject();
                for(auto & n: na){
                    names << n;
                }
                dxflayout->formDxfFile->ctrlPannel->UpdateProjectSelection(names,d.second);
                PtrJsonSetting->UpdateData(1);
            }
                break;
            default:
                break;
            }

            std::lock_guard<std::mutex> lck(mtxCmd);
            commandList.pop_front();
        }

        {
            static int count = 10;
            bool isPLCConnected = settingLayout->isConnectedPLC();
            static bool isPLCConnectedBak = !isPLCConnected; ;//= settingLayout->isConnectedPLC();
            if(isPLCConnectedBak != isPLCConnected){
                isPLCConnectedBak = isPLCConnected;
                if(isPLCConnected){
                    FormHistory::Ins()->addInfo(tr("PLC 连接成功  PLC connection OK"));
                    setWindowTitle(tr("LED Check Machine       PLC OK"));
                }
                else
                {
                    FormHistory::Ins()->addInfo(tr("PLC未连接，需要开启MC ASCII协议  PLC connection failed， MC ASCII protocal is need"));
                    setWindowTitle(tr("LED Check Machine       PLC Failed"));
                }
            }


            if(isPLCConnected){
                //2 second
                if(0==(count%20)){
                    for(int i = 0; i < 2 ; i++ ){
                        if(0==Machine::Ins()->isUpdatePath[i]){
                            dxflayout->formDxfFile->updatePath(i);
                        }
                    }
                }


                //heart beat
                if(0==count){
                    std::vector<unsigned short> Datas;
                    Datas.push_back(5);
                    settingLayout->sendPLCData(Datas,PLCHEARTBEAT);
                }
            }

            if(count > 0){
                count--;
            }
            else {
                count = 20;
            }

            for(int idx = 0; idx < 2 ; idx++ ){
                if(Machine::Ins()->ContinueSnap[idx])
                {
                    auto &Evt = Machine::Ins()->threadCamera[idx].evt;
                    if(!Evt.State()){
                        Evt.setCommand("Display");
                        Evt.setIndex(-1);
                        Evt.SetEvent();
                    }
                }
            }
        }
    });
    timer.start();

    // getMESParser()->setPort(503);
}

void MainWindow::InitLoadDxf()
{
    for(int Idx = 0; Idx < 2; Idx++){
        QString DXFFilePath = GetSettingS(KEY_DXF_PATH(Idx));
        int DXFStartFrom = GetSettingI(KEY_STARTFROM(Idx));
        dxflayout->formDxfFile->readFile(DXFFilePath,Idx, false ,(ALIGN_CORNER)DXFStartFrom);
        dxflayout->formDxfFile->updatePath(Idx);
    }
}


size_t MainWindow::getLEDQty(int mapIdx){
    return pMainWin->dxflayout->formDxfFile->getLEDQty(mapIdx);
}

void MainWindow::DelayInit()
{
    FormHistory::Ins()->addInfo(tr("启动程序...相机请命名为1,2"));
    connect( dxflayout->formDxfFile->ctrlPannel, &FormDxfFileCtrlPannel::changeProject, [=](QString Name){
        dxflayout->formDxfFile->StopTimer();
        //MSerials::SaveSettingData(Name);
        SetPrjS(CONFIG_PRJ_NAME,Name);
        SAVE_ALL_CONFIG();
        MSerials::InitSettingData();
        //通知切换项目时候所有的数据需要更新
        settingLayout->switchParameter();
        InitLoadDxf();
        PtrJsonSetting->UpdateData(2);

        dxflayout->formDxfFile->startTimer();
        qDebug() << "切换项目 " << Name;
    });
    InitLoadDxf();
}


MESParser * MainWindow::getMESParser()
{
    return MESParser::Ins();
}

MainWindow::~MainWindow()
{
    globalStop = true;
    saveImage.stopThread();
    Machine::Ins()->Clear();
    delete ui;
    Camera::Ins()->Close();
}


