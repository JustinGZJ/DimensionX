#include "threadplc.h"
#include <chrono>
#include <thread>
#include <QDebug>
#include "../third_party/MSerialsPLC/MSerialsPLC.h"
#include "Windows.h"


#define SUB_TO_ZERO(x) do{if(x>0) x--;}while(0)

unsigned long long clock64()
{
    auto now = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();
    return duration;
}

ThreadPLC::ThreadPLC(QObject *parent)
    : QThread{parent}
{
    PLCData.resize(PLCDataBufferLen);
    qDebug() << " allocate for PLC memory size is " << PLCData.size();
}


//似乎qt的多线程并不好用，winapi能最大效率核心
unsigned int threadForPLC(void *p){
    ThreadPLC * pDlg = reinterpret_cast<ThreadPLC*>(p);
    pDlg->_run();
    return 0;
}


QVector<unsigned short> TempData;
void ThreadPLC::_run()
{
    int LostCnt = 5;
    // auto tickUpdate = clock64();
    // double period10000 = 0;
    // int countLoop = 0;
    // unsigned long long maxCost = 0;

    int CountMustReadData = 1;
    while(getRunState()){
        if(false == isConnected){
            try{
                std::this_thread::sleep_for(std::chrono::milliseconds(1000));
                if(Kit::isIPValid(PLC_ip)){
                    auto Ip = PLC_ip.toStdString();
                    isConnected = SocketInit(Ip.c_str(), host);
                    qDebug() << "connect PLC OK";
                    ToPLCClear();
                    FromPLCClear();
                    if(isConnected){
                        LostCnt = 15;
                        emit connectState(isConnected);
                    }
                }
            }
            catch(std::exception & e)
            {
                (void)e;
                isConnected = false;
            }
        }
        else
        {
            //要发给PLC的数据,要进行调度，读取数据必须高频率运行，如果队列里有一堆数据，也必须读取
            if((ToPLCSize() < 1) || (CountMustReadData < 1)){
                //由2变成3，表示多给点时间去写
                CountMustReadData = WillPLCDataRead.size() + 3;
                for(auto & r : WillPLCDataRead){
                    CmdPLC Cmd(PLC_READ);
                    Cmd.AppendInfo = r.AppendInfo;
                    Cmd.NeedBack = 0;
                    Cmd.DataLen = r.DataLen;
                    Cmd.Address = r.PLCDataStart;
                    Cmd.NeedBack = true;
                    ToPLCPushBack(Cmd);
                }
                if(CoreAffinity < 0){
                    std::this_thread::sleep_for(std::chrono::milliseconds(1));
                }
            }

            if(CountMustReadData > 0){
                CountMustReadData--;
            }
            auto Cmd = ToPLCPopFront();
            switch(Cmd.Cmd)
            {
            case PLC_READ:
            {
#if 0
                auto startTick = clock64();
#endif
                auto Datas = MC_ReadShorts(Cmd.AppendInfo,Cmd.Address,Cmd.DataLen);

#if 0
                auto endTick = clock64();
                auto cost = endTick - startTick;
                countLoop++;
                if(cost > maxCost){
                    maxCost = cost;
                }
                if(countLoop > 10000){
                    countLoop = 0;
                    qDebug() <<"max cost " << maxCost;
                    maxCost = 0;
                }
#endif

                //似乎QVector传递比vector快？
                if(Datas.size() < Cmd.DataLen){
                    SUB_TO_ZERO(LostCnt);
                }
                else{
                    LostCnt = 50;
                }
                //if any value changed from plc, then send data
                if("D" == Cmd.AppendInfo)
                {
                    bool isUpdate = (1==Cmd.NeedBack)? true : false;
                    int DataStart = Cmd.Address;
                    int DataEnd = static_cast<int>(Datas.size()) + DataStart;
                    int i = 0;
                    try{
                        for(int idx = DataStart; idx < DataEnd; idx++){
                            if(PLCData.at(idx) != Datas[i]){
                                isUpdate = true;
                                PLCData[idx] = Datas[i];
                            }
                            i++;
                        }
                    }catch(std::exception & e){
                        qDebug() << "error  to  refresh plc data";
                        (void)e;
                    }

                    if(isUpdate){
                        TempData.resize(Datas.size());
                        memcpy((void*)TempData.data(), (void*)(&Datas[0]), sizeof(short)*Datas.size());
                        emit dataReady(TempData, Cmd.Address, "D");
                    }
                }
            }
            break;
            case PLC_WRITE:
            {
                int Result = MC_WriteUShorts(Cmd.AppendInfo,Cmd.Address, Cmd.data, 0, (bool)Cmd.isDebug);
                if(ERROR_NONE != Result){
                    SUB_TO_ZERO(LostCnt);
                }
                else{
                    LostCnt = 15;
                }
            }
            break;
            case PLC_DISCONNECT:
            {
                //disconnect by hand
                SocketClear();
                isConnected = false;
                emit connectState(isConnected);
            }
            break;
            default:
                break;
            }

            //disconnect if lost plc
            if((LostCnt < 1) && (true == isConnected)){
                SocketClear();
                isConnected = false;
                emit connectState(isConnected);
            }
        }



    } //endwhile
}

void ThreadPLC::run()
{
    //__beginthreadex
    auto  Handle = (HANDLE)_beginthreadex(nullptr, 0, threadForPLC, this, 0, 0);
    if(CoreAffinity > -1){
        SetThreadAffinityMask(Handle, CoreAffinity);
        qDebug() << "binding core to " << CoreAffinity;
    }
   // _run();
}
