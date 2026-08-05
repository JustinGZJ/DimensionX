#include "pch.h"
#include "machine.h"
#include "../../WidgetCAD/canvasview.h"
#include "wrapmat.h"
#include "formsettinglayout.h"
#include "dialogsettingcheckleak.h"
#include "ui_formsettinglayout.h"
#include "QHBoxLayout"
#include "cvalgrothim.h"

clock_t clk_plcsend = clock();


short DCSwitchState[2] = {0,0};
short RecheckState[2] = {0,0};
bool DebugMode = false;
uchar CalSum(uchar *data, size_t n);
QByteArray IT6823_EnableRemote(uchar ID = 0);
QByteArray IT6823_Switch(uchar On = 1,uchar ID = 0);
QByteArray IT6823_SetVoltage(double Voltage,uchar ID = 0);
QByteArray IT6823_SetCurrent(double Current,uchar ID = 0);
QByteArray IT6823_Query(uchar ID = 0);
void SerialPortParser(FormSerialPort * port, int Index, float DestV = 32.0, float DestI = 0.2);

#define NOT_FULL() (formPLC->threadPLC.ToPLCSize() < 200)

//time out
unsigned long long checkTimeOut[2] = {0,0};
extern bool isEnableCheck;
void FormSettingLayout::UserActionWhenGetData(QVector<unsigned short> FromPLCData, int idx)
{
    //检测状态,检测中为1
    const int RunningBias = 16;
    //结果状态，0 invalid  1 ng 2 ok
    const int ResultBias = 6;
    //目标索引偏移地址
    const int DestIndex = 10;
    //目标X偏移地址
    const int DestXBias = 11;
    //目标Y偏移地址
    const int DestYBias = 13;
    //检测完毕信号偏低地址
    const int CheckOverBias = 15;
    //DC Open
    const int DCSwitchBias = 23;
    //触发偏移地址
    const int TriggerBias = 18;

    const int CurrentXBias = 19;

    const int CurrentYBias = 21;
    //  const int
    int DataAdd = PLCCH1DATAADD;
    int InfoAdd = PLCCH1INFOADD;
    int ResultAdd = PLCCH1RESLADD;
    if(0 != idx){
        idx = 1;
        DataAdd = PLCCH2DATAADD;
        InfoAdd = PLCCH2INFOADD;
        ResultAdd = PLCCH2RESLADD;
    }


    if(false == isEnableCheck){
        //ok
        {
            auto res =  WrapMat::RESULT::OK;
            std::vector<unsigned short> ToPLCData;
            ToPLCData.push_back(res);
            sendPLCData(ToPLCData, ResultBias + InfoAdd);
        }

        {
            //over
            std::vector<unsigned short> ToPLCData;
            ToPLCData.push_back(1);
            sendPLCData(ToPLCData, CheckOverBias + InfoAdd);
        }
        return;
    }


    float DestX = 0.0;
    float DestY = 0.0;
    //没有任何变化，说明检测完毕了
    auto curClk = clock64();

    //检测上升沿
    static bool isRunningBak[2] = {true,true};
    //触发上升沿使用
    static short TriggerBak[2] = {0,0};
    //需要去检测的索引使用
    static short ToCheckIndex[2] = {0,0};
    //检测完毕信号使用
    static short CheckOver[2] = {0,0};

    static std::atomic<int> TriggerBuffer[2] = {0,0};
    //其他地方不要改
    if(FromPLCData.size() >= 30){
        if(WrapMat::CameraResults().size() <= idx){
            WrapMat::CameraResults().resize(1+idx);
        }
        bool isRunning = !!FromPLCData[RunningBias];
        if(isRunning != isRunningBak[idx]){
            Machine::Ins()->PLCRunning[idx] = isRunning;
            isRunningBak[idx]  = isRunning;
            //上升沿就清空数据
            if(isRunning){

                std::vector<unsigned short> ToPLCData;
                ToPLCData.push_back(0);
                sendPLCData(ToPLCData, CheckOverBias + InfoAdd);

                RecheckState[idx] = 0;
                WrapMat::CameraResults().at(idx) = 0;
                RecheckDataClear(idx);
                CheckOver[idx] = 0;
                checkTimeOut[idx] = curClk;
                //开始检测的索引为1
                //索引数值，是看要检测的点位，先从sort开始，然后sort遍历完毕看recheck
                ToCheckIndex[idx] = 1;
                //索引数值，随着检测触发+1增长
                Machine::Ins()->CurrentCheckIndex.at(idx) = 1;

            }
            else
            {
                //上升沿下降沿都清空一下这个状态
                //RecheckState[idx] = 0;
                Machine::Ins()->CurrentCheckIndex.at(idx) = 0;
                ToCheckIndex[idx] = 0;
#if 0
                {
                    std::vector<unsigned short> ToPLCData;
                    ToPLCData.push_back(0);
                    sendPLCData(ToPLCData, TriggerBias + InfoAdd);
                    //    qDebug() << "Dx "<< DestX << " Dy "<< DestY << " fdx " << fDx << " fdy " << fDy;
                }
#endif

            }
        }

        //不允许一直拍摄
        if(isRunning && (0!=Machine::Ins()->ContinueSnap[idx]))
        {
            Machine::Ins()->ContinueSnap[idx] = 0;
        }
        if( (0==CheckOver[idx]) &&  isRunning && ((curClk - checkTimeOut[idx]) > 5000))
        {
            FormHistory::Ins()->addInfo(tr("led is ng for camera isnt triggered for a while"));
            WrapMat::CameraResults().at(idx) = WrapMat::RESULT::NG;
            CheckOver[idx] = 1;
        }
        //07为不良品
        //result data
        {
            unsigned short result =  WrapMat::RESULT::OK;
            if(HAS_MASK(WrapMat::CameraResults().at(idx), WrapMat::RESULT::NG))
            {
                result =  WrapMat::RESULT::NG;
                RecheckDataClear(idx);
            }
            else if(HAS_MASK(WrapMat::CameraResults().at(idx), WrapMat::RESULT::OK))
            {
                result =  WrapMat::RESULT::OK;
            }

            Machine::Ins()->PLCBuffCheckResult[idx] = FromPLCData[ResultBias];

#if 0
            if(isRunning && (0!=FromPLCData[ResultBias])){
                if(NOT_FULL()){
                        std::vector<unsigned short> ToPLCData;
                        ToPLCData.push_back(0);
                        sendPLCData(ToPLCData, ResultBias + InfoAdd);
                }
            }
            else if((!isRunning) && (FromPLCData[ResultBias] != result))
            {
                if(NOT_FULL()){
                        std::vector<unsigned short> ToPLCData;
                        ToPLCData.push_back(result);
                        sendPLCData(ToPLCData, ResultBias + InfoAdd);
                }
            }
#else
            if((FromPLCData[ResultBias] != result))
            {
                //if(NOT_FULL())
                {
                    std::vector<unsigned short> ToPLCData;
                    ToPLCData.push_back(result);
                    sendPLCData(ToPLCData, ResultBias + InfoAdd);
                }
            }



#endif

            if((FromPLCData[CheckOverBias] != CheckOver[idx]) && (2 != CheckOver[idx])){
                if(NOT_FULL()) {
                    std::vector<unsigned short> ToPLCData;
                    ToPLCData.push_back(CheckOver[idx]);
                    sendPLCData(ToPLCData, CheckOverBias + InfoAdd);
                }
            }

            Machine::Ins()->isOver[idx] = FromPLCData[CheckOverBias];


        }
        //end result data

        //发送目标索引号
        //排列好的点
        auto & Sorted = SortedData[idx];
        //复查的点
        auto & Recheck = RecheckData[idx];
        //总点数
        auto TotalSize = Sorted.size() + Recheck.size();

        int fValue = ((0xFFFF&FromPLCData[DestXBias]) | (FromPLCData[1 + DestXBias] << 16));
        float fDx = *(float*)&fValue;
        Machine::Ins()->PLCBuffDestX[idx] = fDx;

        fValue = ((0xFFFF&FromPLCData[DestYBias]) | (FromPLCData[1 + DestYBias] << 16));
        float fDy = *(float*)&fValue;
        Machine::Ins()->PLCBuffDestY[idx] = fDy;

        try{
            //注意这个应该去索引的idx的起始是从1开始的，shouldIdx因该从0开始，遍历完毕sorted后再遍历recheck
            int shouldIdx = Machine::Ins()->CurrentCheckIndex.at(idx);
            static int shouldIdxBak[MACHINE_CHANNEL] = {0,0};
            if(shouldIdxBak[idx] != shouldIdx)
            {
                shouldIdxBak[idx] = shouldIdx;
                if(shouldIdx > TotalSize){
                    //384 > 384
                    //2 is mean temp data
                    CheckOver[idx] = 2;
                }
                else if(shouldIdx > 0)
                {
                    //(384-1)%384 = 383
                    auto CurrentIdx = (shouldIdx - 1)%(Sorted.size());
                    //发送个PLC的index，需要+1
                    //必须先发坐标
                    //384 > 384  a
                    if(shouldIdx > (Sorted.size())){
                        //bug, 应该？
                        DestX = RecheckData[idx].at(CurrentIdx).x;
                        DestY = RecheckData[idx].at(CurrentIdx).y;
                        RecheckState[idx] = 1;
                        ToCheckIndex[idx] = RecheckData[idx].at(CurrentIdx).SnapIndex;
                    }
                    else
                    {
                        DestX = Sorted.at(CurrentIdx).x;
                        DestY = Sorted.at(CurrentIdx).y;
                        ToCheckIndex[idx] = 1 + CurrentIdx;
                    }


                    //发现目标数值不一样,将坐标发送给PLC，误差为0.01mm， 不可以notfull
                    // if((abs(fDx-Dx) > 0.01) || (abs(fDy-Dy) > 0.01))
                    {
                        std::vector<unsigned short> ToPLCData;
                        int Value = *(int*)&DestX;
                        ToPLCData.push_back((unsigned short)(Value >> 0) & 0xFFFF);
                        ToPLCData.push_back((unsigned short)(Value >> 16) & 0xFFFF);
                        Value = *(int*)&DestY;
                        ToPLCData.push_back((unsigned short)(Value >> 0) & 0xFFFF);
                        ToPLCData.push_back((unsigned short)(Value >> 16) & 0xFFFF);
                        sendPLCData(ToPLCData, DestXBias + InfoAdd);
                        const QString PointSendLog =
                            QStringLiteral("[PointSend] CH=%1 RequestIndex=%2 Source=%3 SourceIndex=%4 "
                                           "CheckIndex=%5 SendX=%6 SendY=%7 CurrentX=%8 CurrentY=%9 "
                                           "PLCDestX=%10 PLCDestY=%11 Address=D%12 "
                                           "RawData=[%13,%14,%15,%16]")
                                .arg(idx + 1)
                                .arg(shouldIdx)
                                .arg(RecheckState[idx] ? QStringLiteral("Recheck")
                                                       : QStringLiteral("Sorted"))
                                .arg(CurrentIdx)
                                .arg(ToCheckIndex[idx])
                                .arg(DestX, 0, 'f', 4)
                                .arg(DestY, 0, 'f', 4)
                                .arg(Machine::Ins()->CurrentX.at(idx), 0, 'f', 4)
                                .arg(Machine::Ins()->CurrentY.at(idx), 0, 'f', 4)
                                .arg(fDx, 0, 'f', 4)
                                .arg(fDy, 0, 'f', 4)
                                .arg(DestXBias + InfoAdd)
                                .arg(ToPLCData.at(0))
                                .arg(ToPLCData.at(1))
                                .arg(ToPLCData.at(2))
                                .arg(ToPLCData.at(3));
                        qInfo().noquote() << PointSendLog;
                        FormHistory::Ins()->addInfo(PointSendLog);
                    }

#if 0
                    //发现目标数值不一样,上面不可以not full
                    if((FromPLCData[DestIndex] != ToCheckIndex[idx])){
                        std::vector<unsigned short> ToPLCData;
                        ToPLCData.push_back(ToCheckIndex[idx]);
                        sendPLCData(ToPLCData, DestIndex + InfoAdd);
                    }
#endif

                }
            }
            else if(!isRunning)
            {
                if((FromPLCData[DestIndex] != 0) && NOT_FULL()){
                    std::vector<unsigned short> ToPLCData;
                    ToPLCData.push_back(0);
                    sendPLCData(ToPLCData, DestIndex + InfoAdd);
                }
            }



            //怀疑plc刷新了 10 这个偏移地址，需要强制刷新
            if(isRunning){
                //发现目标数值不一样,上面不可以not full
                if((FromPLCData[DestIndex] != ToCheckIndex[idx])){
                    std::vector<unsigned short> ToPLCData;
                    ToPLCData.push_back(ToCheckIndex[idx]);
                    sendPLCData(ToPLCData, DestIndex + InfoAdd);
                }
            }



        }
        catch(std::exception & e)
        {
            (void)e;
        }
        //end recheck

        //需要在检测状态中， 才会发结束型号
        if(!isRunning){
            CheckOver[idx] = 0;
        }
        else if((2 == CheckOver[idx]) && CvAlgrothim::Ins()->isBufferEmpty(idx)){
            CheckOver[idx] = 1;
        }

        Machine::Ins()->PLCToCheck[idx] = FromPLCData[DestIndex];
        auto CurrentTriggerData = FromPLCData[TriggerBias];
        if(CurrentTriggerData != TriggerBak[idx]){
            checkTimeOut[idx] = curClk;
            TriggerBak[idx] = CurrentTriggerData;
            Machine::Ins()->PLCTirggerIndex[idx] = CurrentTriggerData;
            if(isRunning)
            {
                if(CurrentTriggerData > 0)
                {
                    Machine::Ins()->CurrentCheckIndex.at(idx)++;
                    if(Machine::Ins()->ContinueSnap[idx]){
                        Machine::Ins()->ContinueSnap[idx] = false;
                    }
                    auto &Evt = Machine::Ins()->threadCamera[idx].evt;
                    //拍摄数值为正的表示是需要检测的，负数则认为不是检测的，是display的
                    if(TriggerBak[idx] > 0){
                        TriggerBuffer[idx]++;
                    }

                    //bug,应该使用队列去弄的
                    if(TriggerBuffer[idx] > 0){
                        if(!Evt.State()){
                            if(!RecheckState[idx])
                            {
                                Evt.setCommand("Check");
                            }
                            else
                            {
                                Evt.setCommand("Recheck");
                            }
                            Evt.setExtraData(TriggerBuffer[idx], TriggerBuffer[idx]);
                            //注意-1的目的是什么，因为PLC序号从1开始的
                            Evt.setIndex(FromPLCData[TriggerBias]-1);
                            Evt.timeStampEvt =  clock64();
                            Evt.SetEvent();
                            TriggerBuffer[idx] = 0;
                        }
                        Machine::Ins()->CurrentPointIndex[idx] = TriggerBak[idx] - 1;
                    }
                }
            }
            else
            {
                auto &Evt = Machine::Ins()->threadCamera[idx].evt;
                if(TriggerBak[idx] > 0){
                    if(!Evt.State()){
                        Evt.setCommand("Display");
                        Evt.setIndex(FromPLCData[TriggerBias]);
                        Evt.SetEvent();
                    }
                    else{
                        QString Error = tr("trigger camera too fast, or lost data, please slow down or more perfermace computer, Value ") + QString::number(TriggerBak[idx]);
                        FormHistory::Ins()->addInfo(Error);
                    }
                }
                // Machine::Ins()->ShouldCheckIndex.at(idx) = 0;
                // ToCheckIndex[idx] = 0;
            }
        }

        //实时显示当前位置
        int Value = (FromPLCData[CurrentXBias]&0xFFFF) | ((FromPLCData[CurrentXBias+1]&0xFFFF)<<16);
        Machine::Ins()->CurrentX[idx] = *(float*)&Value;
        Value = (FromPLCData[CurrentYBias]&0xFFFF) | ((FromPLCData[CurrentYBias+1]&0xFFFF)<<16);
        Machine::Ins()->CurrentY[idx] = *(float*)&Value;
        DCSwitchState[idx] = !FromPLCData[DCSwitchBias];




    }
}


FormSettingLayout::FormSettingLayout(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::FormSettingLayout)
{
    ui->setupUi(this);
    //初始化种类
    //init classes
    static auto saveStringItems = [=](int sel)->void{
        {
            auto allOk = ListOK->getItems();
            QString ListSaveOK;
            for(auto & s: allOk)
            {
                ListSaveOK = ListSaveOK + s + ";";
            }
            SetSettingS(KEY_OK_STR,ListSaveOK);
        }

        {
            auto allOk = ListRepeatCheck->getItems();
            QString ListSaveOK;
            for(auto & s: allOk)
            {
                ListSaveOK = ListSaveOK + s + ";";
            }
            SetSettingS(KEY_REPEAT_STR,ListSaveOK);
        }

        OKList.clear();
        RepeatCheckList.clear();
        auto OriginOK = GetSettingS(KEY_OK_STR);
        auto Splited = OriginOK.split(";");
        for(auto & s : Splited )
        {
            auto AddString = s.trimmed();
            if(AddString.length()> 0)
            {
                OKList << AddString;
            }
        }
        QString OriginRepeat = GetSettingS(KEY_REPEAT_STR);
        Splited = OriginRepeat.split(";");
        for(auto & s : Splited )
        {
            auto AddString = s.trimmed();
            if(AddString.length()> 0)
            {
                RepeatCheckList << AddString;
            }
        }
        WrapMat::getClassesOK().clear();
        WrapMat::getClassesRecheck().clear();
        for(auto ok: OKList){
            WrapMat::getClassesOK().push_back(ok.toStdString());
        }
        for(auto ok: RepeatCheckList){
            WrapMat::getClassesRecheck().push_back(ok.toStdString());
        }

        MSerials::SaveSettingData();
        (void)sel;
    };

    static auto updateListWidetItems = [=](int sel)->void{
        Total.clear();
        OKList.clear();
        RepeatCheckList.clear();
        auto OriginOK = GetSettingS(KEY_OK_STR);
        auto Splited = OriginOK.split(";");
        for(auto & s : Splited )
        {
            auto AddString = s.trimmed();
            if(AddString.length()> 0)
            {
                OKList << AddString;
            }
        }
        QString OriginRepeat = GetSettingS(KEY_REPEAT_STR);
        Splited = OriginRepeat.split(";");
        for(auto & s : Splited )
        {
            auto AddString = s.trimmed();
            if(AddString.length()> 0)
            {
                RepeatCheckList << AddString;
            }
        }

        auto names = CvAlgrothim::Ins()->getDetectionClasses();
        for(auto & n : names){
            auto Item = QString::fromStdString(n);
            if(!OKList.contains(Item)&& !RepeatCheckList.contains(Item))
            {
                Total << Item;
            }
        }

        WrapMat::getClassesOK().clear();
        WrapMat::getClassesRecheck().clear();
        for(auto ok: OKList){
            WrapMat::getClassesOK().push_back(ok.toStdString());
        }
        for(auto ok: RepeatCheckList){
            WrapMat::getClassesRecheck().push_back(ok.toStdString());
        }

        ListTotal->clear();
        ListOK->clear();
        ListRepeatCheck->clear();
        ListTotal->addItems(Total);
        ListOK->addItems(OKList);
        ListRepeatCheck->addItems(RepeatCheckList);
        (void)sel;
    };


    ListTotal = new MListWidget(Total, nullptr);
    ListOK = new MListWidget(OKList, nullptr);
    ListRepeatCheck = new MListWidget(RepeatCheckList, nullptr);
    updateListWidetItems(0);

    connect(ListTotal, &MListWidget::eventInfo,[=](int sel){saveStringItems(sel);});
    connect(ListOK, &MListWidget::eventInfo,[=](int sel){saveStringItems(sel);});
    connect(ListRepeatCheck, &MListWidget::eventInfo,[=](int sel){saveStringItems(sel);});

    ui->horizontalLayout_Total->addWidget(ListTotal);
    ui->horizontalLayout_OK->addWidget(ListOK);
    ui->horizontalLayout_Repeat->addWidget(ListRepeatCheck);

    //如果有变化，就通知更新
    PtrJsonSetting->eventUpdate = updateListWidetItems;
    //end init classes



    TableParaMgr = new MTableWidget();
    ui->gridLayout_ParaMgr->addWidget(TableParaMgr);
    UpdateProject();
    TableParaMgr->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(TableParaMgr, &QTableWidget::customContextMenuRequested, [=](const QPoint &pos){
        QTableWidgetItem *item = TableParaMgr->itemAt(pos);
        if (item) {
            auto PrjsName = MSerials::Tools::DirNames("./Conf");
            {
                if(1==PrjsName.size())
                {
                    QMessageBox::information(nullptr, "Tip", tr("at least 1 project is needed"));
                }
                else
                {
                    QMessageBox::StandardButton reply = QMessageBox::question(this, tr("Delete Column"), tr("Are you sure to delete this column?"), QMessageBox::Yes|QMessageBox::No);
                    if (reply == QMessageBox::Yes) {
                        // Implement column deletion logic here
                        QString cmd = "rmdir /s /q \"./Conf/"+item->text() + "\"";
                        system(cmd.toStdString().c_str());
                        auto FilesName = UpdateProject();
                        QStringList listName;
                        for(auto & n :FilesName){
                            listName << n;
                        }
                        auto CurName = GetPrjS(CONFIG_PRJ_NAME);
                        if (std::find(FilesName.begin(), FilesName.end(), CurName) != FilesName.end()) {
                            emit changeProject(listName, CurName);
                        }
                        else if(!FilesName.empty())
                        {
                            emit changeProject(listName, FilesName.at(0));
                        }

                    }
                }
            }
        }
    });

    // Enable left-click selection and display item content
    connect(TableParaMgr, &QTableWidget::itemClicked, [=](QTableWidgetItem *item){
        if (item) {
            // Display item content
            QString content = item->text();
            ui->lineEdit_PrjName->setText(content);
            auto FilesName = MSerials::Tools::DirNames("./Conf");
            QStringList listName;
            for(auto & n :FilesName){
                listName << n;
            }
            emit changeProject(listName, content);
        }
    });


    switchParameter();

    serialPort1 = new FormSerialPort(ui->widget_dc_supply);
    serialPort2 = new FormSerialPort(ui->widget_dc_supply_2);

    //注意 QList 不支持 std::exception
    auto portList = serialPort1->listPort();
    serialPort2->listPort();
    std::vector<QString> portlist;
    for(auto & s : portList){
        portlist.push_back(s);
    }

    serialPort1->setTitle(tr("DC supply 1"));
    serialPort2->setTitle(tr("DC supply 2"));
    //以下功能需要修改， 大概意思考虑遍历出的列表里是否有Port1和Port2这个字符串没有,如果有就打开串口，如果没有则从portlist里取出可以打开的串口依次打开
    {
        auto Port1 = GetPrjS(KEY_PORT(0));
        auto Port2 = GetPrjS(KEY_PORT(1));
        if(portList.contains(Port1))
        {
            serialPort1->setDefaultPara(portlist.at(0),Baund4800,PARNONE, DATA8, STOP1, true) ;
        }
        else
        {
            try{
                Port1 = portlist.at(0);
                bool res = serialPort1->setDefaultPara(portlist.at(0),Baund4800,PARNONE, DATA8, STOP1, true) ;
                if(res){
                    SetPrjS(KEY_PORT(0), portlist.at(0));
                    SAVE_ALL_CONFIG();
                }
            }catch(std::out_of_range & e)
            {
                (void)e;
            }
        }

        if(portList.contains(Port2))
        {
            if(Port2 != Port1){
                serialPort2->setDefaultPara(Port2,Baund4800,PARNONE, DATA8, STOP1, true) ;
            }
        }
        else
        {
            try{
                auto Port = portlist.at(1);
                if(Port == Port1){
                    Port = portlist.at(0);
                }
                bool res = serialPort2->setDefaultPara(Port,Baund4800,PARNONE, DATA8, STOP1, true) ;
                if(res){
                    SetPrjS(KEY_PORT(1), Port);
                    SAVE_ALL_CONFIG();
                }
            }catch(std::out_of_range & e)
            {
                (void)e;
            }
        }

    }

    connect(serialPort1, &FormSerialPort::connectState,[=](bool isOpen){
        if(isOpen){
            qDebug() << "open port1 success and save data " << serialPort1->currentCom();
            SetPrjS(KEY_PORT(0), serialPort1->currentCom());
            SAVE_ALL_CONFIG();
        }
    });

    connect(serialPort2, &FormSerialPort::connectState,[=](bool isOpen){
        if(isOpen){
            qDebug() << "open port2 success and save data " << serialPort2->currentCom();
            SetPrjS(KEY_PORT(1), serialPort2->currentCom());
            SAVE_ALL_CONFIG();
        }
    });

    QTimer * timer = new QTimer();
    timer->setInterval(10);
    connect(timer,&QTimer::timeout, [=](){
        SerialPortParser(serialPort1,0,0,0);
        SerialPortParser(serialPort2,1,1,1);
    });
    timer->start();

    formPLC = new FormPLC();
    connect(formPLC, &FormPLC::changeIp,[=](QString IP){
        SetPrjS(KEY_MODBUS_IP,IP);
        SAVE_ALL_CONFIG();
    });

    connect(formPLC, &FormPLC::dataReady, [=](QVector<unsigned short> Data, int Address, const char* Area){
        switch(Address){
        case PLCCH1DATAADD:
            Machine::Ins()->isUpdatePath[0] = 1;
            FormHistory::Ins()->addInfo(tr("通道一数据发送完毕，CH1 Send data over"));
            //qDebug() << "send to map 1 ok get data from address " <<  Address;
            break;
        case PLCCH2DATAADD:
            Machine::Ins()->isUpdatePath[1] = 1;
            FormHistory::Ins()->addInfo(tr("通道二数据发送完毕，CH2 Send data over"));
            break;
        case PLCCH1INFOADD:
            UserActionWhenGetData(Data,0);
            break;
        case PLCCH2INFOADD:
            UserActionWhenGetData(Data,1);
            break;
        default:
        {
            float data = 0;
            if(Data.size() > 1){
                int Value = (Data[0]&0xFFFF) | ((Data[1]&0xFFFF)<<16);
                data = *(float*)&Value;
            }
            qDebug() << "recv " << Address << " Data "  << Data << " float " << data;
        }
        break;
        }

    });

    ThreadPLC::ReadInfo re;
    re.PLCDataStart = PLCCH1INFOADD;
    re.DataLen = 32;
    formPLC->threadPLC.WillPLCDataRead.push_back(re);
    re.PLCDataStart = PLCCH2INFOADD;
    re.DataLen = 32;
    formPLC->threadPLC.WillPLCDataRead.push_back(re);

    connect(formPLC, &FormPLC::changeIp, [=](QString Ip){
        SetPrjS(KEY_MODBUS_IP,Ip);
        SAVE_ALL_CONFIG();
    });

    formPLC->Init(GetPrjS(KEY_MODBUS_IP), 5000, 1);
}


void FormSettingLayout::switchParameter()
{
    {
        double V = GetSettingD(KEY_DC_VOLTAGE(0));
        double A = GetSettingD(KEY_DC_CURRENT(0));
        ui->lineEdit_SetV_1->setText(QString::number(V,'f',2));
        ui->lineEdit_SetA_1->setText(QString::number(A,'f',2));
    }

    {
        double V = GetSettingD(KEY_DC_VOLTAGE(1));
        double A = GetSettingD(KEY_DC_CURRENT(1));
        ui->lineEdit_SetV_2->setText(QString::number(V,'f',2));
        ui->lineEdit_SetA_2->setText(QString::number(A,'f',2));
    }


    {
        int Idx = 0;
        int Value = GetSettingI(KEY_RECHECK_LED(Idx));
        if(!Value){
            ui->pushButton_NeedRecheckEmpty_1->setStyleSheet("background-color: #FE6599");
        }
        else
        {
            ui->pushButton_NeedRecheckEmpty_1->setStyleSheet("background-color: #65FE99");
        }
    }
    {
        int Idx = 1;
        int Value = GetSettingI(KEY_RECHECK_LED(Idx));
        if(!Value){
            ui->pushButton_NeedRecheckEmpty_2->setStyleSheet("background-color: #FE6599");
        }
        else
        {
            ui->pushButton_NeedRecheckEmpty_2->setStyleSheet("background-color: #65FE99");
        }
    }

    ui->pushButton_ConnectPLC_Test->setStyleSheet("background-color: #FE6599");

}


void FormSettingLayout::UpdateSortData(std::vector<Machine::CheckPoint> Data, int mapIdx)
{
    std::lock_guard<std::mutex> lck(mtx);
    CHECK_MAPIDX(mapIdx);
    SortedData[mapIdx] = Data;
}


#if 0
void FormSettingLayout::UpdateRecheckData(std::vector<cv::Point2f> Data, int mapIdx)
{
    std::lock_guard<std::mutex> lck(mtx);
    CHECK_MAPIDX(mapIdx);
    if(Data.empty() && !RecheckData[mapIdx].empty())
    {
        RecheckData[mapIdx].clear();
    }
    else
    {
        RecheckData[mapIdx] = Data;
    }
}
#else
void FormSettingLayout::RecheckDataClear(int mapIdx)
{
    std::lock_guard<std::mutex> lck(mtx);
    CHECK_MAPIDX(mapIdx);
    RecheckData[mapIdx].clear();
}
#endif

void FormSettingLayout::AppendRecheckData(Machine::CheckPoint Data, int mapIdx)
{
    std::lock_guard<std::mutex> lck(mtx);
    CHECK_MAPIDX(mapIdx);
    RecheckData[mapIdx].push_back(Data);
}


size_t FormSettingLayout::RecheckDataSize(int mapIdx)
{
    CHECK_MAPIDX(mapIdx);
    return RecheckData[mapIdx].size();
}

FormSettingLayout::~FormSettingLayout()
{
    formPLC->threadPLC.stop();
    delete ui;
}

void FormSettingLayout::on_pushButton_SetVA_1_clicked()
{
    double V = ui->lineEdit_SetV_1->text().toDouble();
    double A = ui->lineEdit_SetA_1->text().toDouble();
    SetSettingS(KEY_DC_VOLTAGE(0),QString::number(V));
    SetSettingS(KEY_DC_CURRENT(0),QString::number(A));
    MSerials::SaveSettingData();
}


void FormSettingLayout::on_pushButton_SetVA_2_clicked()
{
    double V = ui->lineEdit_SetV_2->text().toDouble();
    double A = ui->lineEdit_SetA_2->text().toDouble();
    SetSettingS(KEY_DC_VOLTAGE(1),QString::number(V));
    SetSettingS(KEY_DC_CURRENT(1),QString::number(A));
    MSerials::SaveSettingData();
}


void FormSettingLayout::on_pushButton_BrightnessSet_1_clicked()
{
    DialogSettingCheckLeak dlg(0);
    dlg.setModal(true);
    dlg.show();
    dlg.exec();
}


void FormSettingLayout::on_pushButton_BrightnessSet_2_clicked()
{
    DialogSettingCheckLeak dlg(1);
    dlg.setModal(true);
    dlg.show();
    dlg.exec();
}

void FormSettingLayout::on_pushButton_NeedRecheckEmpty_1_clicked()
{
    int Idx = 0;
    int Value = GetSettingI(KEY_RECHECK_LED(Idx));
    SetSettingS(KEY_RECHECK_LED(Idx),QString::number(!Value));
    MSerials::SaveSettingData();

    {
        int Value = GetSettingI(KEY_RECHECK_LED(Idx));
        if(!Value){
            ui->pushButton_NeedRecheckEmpty_1->setStyleSheet("background-color: #FE6599");
        }
        else
        {
            ui->pushButton_NeedRecheckEmpty_1->setStyleSheet("background-color: #65FE99");
        }
    }
}


void FormSettingLayout::on_pushButton_NeedRecheckEmpty_2_clicked()
{
    int Idx = 1;
    int Value = GetSettingI(KEY_RECHECK_LED(Idx));
    SetSettingS(KEY_RECHECK_LED(Idx),QString::number(!Value));
    MSerials::SaveSettingData();

    {
        int Value = GetSettingI(KEY_RECHECK_LED(Idx));
        if(!Value){
            ui->pushButton_NeedRecheckEmpty_2->setStyleSheet("background-color: #FE6599");
        }
        else
        {
            ui->pushButton_NeedRecheckEmpty_2->setStyleSheet("background-color: #65FE99");
        }
    }
}


void FormSettingLayout::on_pushButton_ConnectPLC_clicked()
{
    formPLC->show();
    formPLC->exec();
}


void FormSettingLayout::sendPLCData(std::vector<unsigned short> data, int address, int _cmd, const char *area, int NeedBack){
    //不允许超过10个的队列深度
    if(isConnectedPLC()){
        CmdPLC cmd(_cmd);
        cmd.AppendInfo = "D";
        cmd.Address = address;
        if(PLC_READ == _cmd){
            cmd.DataLen = data.size();
        }
        else
        {
            cmd.data = data;
        }
        cmd.NeedBack = NeedBack;
        formPLC->threadPLC.ToPLCPushBack(cmd);
        cmd.isDebug = true;
        // qDebug() << "try to send " << address << " len "<<cmd.data.size();
    }
}

void FormSettingLayout::on_pushButton_ConnectPLC_Test_clicked()
{
    DebugMode = !DebugMode;
    if(DebugMode)
    {
    ui->pushButton_ConnectPLC_Test->setStyleSheet("background-color: #65FE99");
    }
    else
    {
    ui->pushButton_ConnectPLC_Test->setStyleSheet("background-color: #FE6599");
    }
#if 0
    //static short Data = 0;
    if(formPLC->threadPLC.getConnectState()){

        std::vector<unsigned short> Datas;
        float width = 32.334;
        float height = 200;
        short cols = 2;
        short rows = 3;

        width = 123.123;
        int Value = *(int*)&width;
        Datas.push_back((unsigned short)(Value >> 0) & 0xFFFF);
        Datas.push_back((unsigned short)(Value >> 16) & 0xFFFF);
        sendPLCData(Datas,9004);
        sendPLCData(Datas,9004,PLC_READ);
        Datas.clear();


        width = 123.456;
        Value = *(int*)&width;
        Datas.push_back((unsigned short)(Value >> 0) & 0xFFFF);
        Datas.push_back((unsigned short)(Value >> 16) & 0xFFFF);
        sendPLCData(Datas,9000);
        sendPLCData(Datas,9000,PLC_READ);

        Value = (Datas[0]&0xFFFF) | ((Datas[1]&0xFFFF)<<16);
        float data = *(float*)&Value;
        qDebug() << "send Data "  << Datas << " float " << data;

        Datas.clear();

        return;

        Value = *(int*)&width;
        Datas.push_back((unsigned short)(Value >> 0) & 0xFFFF);
        Datas.push_back((unsigned short)(Value >> 16) & 0xFFFF);
        Datas.push_back(cols);




        //宽度
        Value = *(int*)&height;
        Datas.push_back((unsigned short)(Value >> 0) & 0xFFFF);
        Datas.push_back((unsigned short)(Value >> 16) & 0xFFFF);
        Datas.push_back(rows);
        //不良品
        Datas.push_back(0);
        //数量
        Datas.push_back(0);
        Datas.push_back(5);
        sendPLCData(Datas,PLCCH1INFOADD);
        sendPLCData(Datas,PLCCH2DATAADD);
    }
    clk_plcsend = clock();
#endif
}

//项目相关
void FormSettingLayout::on_pushButton_AddPrj_clicked()
{
    QString PrjN = ui->lineEdit_PrjName->text().trimmed();
    if(PrjN.length()<1) return;
    if(PrjN.contains(".") || PrjN.contains("\\") || PrjN.contains("/")){
        QMessageBox::information(nullptr,"Tip",tr("The project name cannot contain special characters . / *"));
        return;
    }
    auto FilesName = MSerials::Tools::DirNames("./Conf");
    if (std::find(FilesName.begin(), FilesName.end(), PrjN) != FilesName.end()) {
        QMessageBox::information(nullptr, "Tip", tr("already has same project name"));
        return;
    }
    //需要保存的参数有电压，电流，亮度，色温？
    //    auto V1 = GetSettingS(KEY_DC_VOLTAGE(0));
    //    auto V2 = GetSettingS(KEY_DC_VOLTAGE(1));

    //    auto A1 = GetSettingS(KEY_DC_CURRENT(0));
    //    auto A2 = GetSettingS(KEY_DC_CURRENT(1));

    MSerials::SaveSettingData(PrjN);
    UpdateProject();
}

std::vector<QString> FormSettingLayout::UpdateProject()
{
    auto FilesName = MSerials::Tools::DirNames("./Conf");
    UpdateSelPrj = false;
    TableParaMgr->clear();
    TableParaMgr->setRowCount((int)FilesName.size());
    TableParaMgr->setColumnCount(1);
    TableParaMgr->horizontalHeader()->setStretchLastSection(true);
    TableParaMgr->horizontalHeader()->setHidden(true);
    TableParaMgr->verticalHeader()->setHidden(true);
    TableParaMgr->setEditTriggers(QAbstractItemView::NoEditTriggers);
    for(size_t idx = 0; idx < FilesName.size(); idx++)
    {
        auto item = TableParaMgr->item((int)idx,0);
        if(item){
            item->setText(FilesName[idx]);
        }
        else {
            TableParaMgr->setItem((int)idx,0,new QTableWidgetItem(FilesName[idx]));
        }
        qDebug() << FilesName[idx];
    }
    UpdateSelPrj = true;
    return FilesName;
}

//项目相关end

uchar CalSum(uchar *data, size_t n){
    uchar sum = 0;
    for(int i = 0 ;i <n;i++){
        sum += data[i];
    }
    return sum;
}

QByteArray IT6823_EnableRemote(uchar ID){

    QByteArray data;
    data.append(0xAA);
    data.append(ID);
    data.append(0x20);
    data.append(0x1);
    //for (int i = 0; i < (25-data.size()); i++) {
    int leftSize = 25-data.size();
    for (int i = 0; i < leftSize; i++) {
        data.append((uchar)0x00);
    }
    uchar sum = CalSum(reinterpret_cast<uchar*>(data.data()), 25);
    data.append(sum);
    return data;
}

QByteArray IT6823_Switch(uchar On, uchar ID){

    QByteArray data;
    data.append(0xAA);
    data.append(ID);
    data.append(0x21);
    data.append(On);
    int leftSize = 25-data.size();
    for (int i = 0; i < leftSize; i++) {
        data.append((char)0x00);
    }
    uchar sum = CalSum(reinterpret_cast<uchar*>(data.data()), 25);
    data.append(sum);
    return data;
}


QByteArray IT6823_SetVoltage(double Voltage,uchar ID){
    int Value = (int)(Voltage*1000);
    QByteArray data;
    data.append(0xAA);
    data.append(ID);
    data.append(0x23);
    data.append((uchar)(((Value)&0xFF)>>0));
    data.append((uchar)(((Value)&0xFF00)>>8));
    data.append((uchar)(((Value)&0xFF0000)>>16));
    data.append((uchar)(((Value)&0xFF000000)>>24));
    int leftSize = 25-data.size();
    for (int i = 0; i < leftSize; i++) {
        data.append((char)0x00);
    }
    uchar sum = CalSum(reinterpret_cast<uchar*>(data.data()), 25);
    data.append(sum);
    return data;
}

QByteArray IT6823_SetCurrent(double Current,uchar ID){
    int Value = (int)(Current*1000);
    QByteArray data;
    data.append(0xAA);
    data.append(ID);
    data.append(0x24);
    data.append((uchar)(((Value)&0xFF)>>0));
    data.append((uchar)(((Value)&0xFF00)>>8));
    int leftSize = 25-data.size();
    for (int i = 0; i < leftSize; i++) {
        data.append((char)0x00);
    }
    uchar sum = CalSum(reinterpret_cast<uchar*>(data.data()), 25);
    data.append(sum);
    return data;
}

QByteArray IT6823_Query(uchar ID){
    QByteArray data;
    data.append(0xAA);
    data.append(ID);
    data.append(0x26);
    int leftSize = 25-data.size();
    for (int i = 0; i < leftSize; i++) {
        data.append((char)0x00);
    }
    uchar sum = CalSum(reinterpret_cast<uchar*>(data.data()), 25);
    data.append(sum);
    return data;
}



enum {
    DC_REMOTE,
    DC_VOL,
    DC_CUR,
    DC_SW,
    DC_QUERY
};

int PortIdx[2] = {0,0};
double Voltage[2] = {0,0};
double Current[2] = {0,0};
void SerialPortParser(FormSerialPort * port, int Index, float DestV , float DestI ){
    (void)DestV;
    (void)DestI;
    CHECK_MAPIDX(Index);
    if(false == port->isOpened()){
        port->setContent(QObject::tr(" Port Closed"));
        return;
    }
    if(port->isLost()){
        port->setContent(QObject::tr(" Lost DC..."));
        port->ClearBuffer();
        //if lost connect device, try to write something to test connection
        auto datas = IT6823_EnableRemote();
        port->Write(datas);
        PortIdx[Index] = DC_REMOTE;
        return;
    }
    else if((port->GetBuffer().length() >= 26))
    {
        //远程,电压，电流，开启关闭, 查询电流电压
        //back
        switch(PortIdx[Index]){
        case DC_REMOTE:
            PortIdx[Index]++;
            break;
        case DC_VOL:
            PortIdx[Index]++;
            break;
        case DC_CUR:
            PortIdx[Index]++;
            break;
        case DC_SW:
        {
        }
            PortIdx[Index]++;
            break;
        case DC_QUERY:
        {
            uchar * Bytes = (uchar*)port->GetBuffer().data();
            int Value = (0xFF&Bytes[3]) | (0xFF00&(Bytes[4]<<8));
            Current[Index] = (double)Value/1000.0;
            Value = (0xFF&Bytes[5]) | (0xFF00&(Bytes[6]<<8)) | (0xFF0000&(Bytes[7]<<16)) | (0xFF000000&(Bytes[8]<<24));
            Voltage[Index] = (double)Value/1000.0;
            QString Str = " V:"+QString::number(Voltage[Index],'f',3) + "\n" +
                          " A:" + QString::number(Current[Index],'f',3);
            port->setContent(Str);
        }
            PortIdx[Index]++;
        default:
            PortIdx[Index] = DC_REMOTE;
            break;
        }
        port->ClearBuffer();
        //send
        switch(PortIdx[Index]){
        case DC_REMOTE:
            port->Write(IT6823_EnableRemote());
            break;
        case DC_VOL:
        {
            double DestV = GetSettingD(KEY_DC_VOLTAGE(Index));
            port->Write(IT6823_SetVoltage(DestV));
        }
        break;
        case DC_CUR:
        {
            double DestI = GetSettingD(KEY_DC_CURRENT(Index));
            port->Write(IT6823_SetCurrent(DestI));
        }
        break;
        case DC_SW:
            port->Write(IT6823_Switch(DCSwitchState[Index]));
            break;
        case DC_QUERY:
            port->Write(IT6823_Query());
            break;
        default:
            break;
        }

    }
}


