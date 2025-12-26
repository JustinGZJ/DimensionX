#ifndef THREADPLC_H
#define THREADPLC_H

#include <QThread>
#include <QVector>
#include "kit.h"

class DIMENSIONPLC_EXPORT ThreadPLC : public QThread
{
    Q_OBJECT
public:
    struct ReadInfo{
        int PLCDataStart = 4600;
        int DataLen = 50;
        std::string AppendInfo = "D";
    };
    std::vector<ReadInfo> WillPLCDataRead;
    //only edit before runstart
    //allocate 1M buffer for plc, a short occured 2 bytes
    //see document,
    /*
        AREA      ADDRESS
        D         0-66535
        EM
    */
    const int PLCDataBufferLen = (512*1024);
    int CoreAffinity = -1;
    std::vector<short> PLCData;

private:
    const int AreaDStart = 0;
    const int AreaDEnd = 65535;
    const int AreaEMStart = (AreaDEnd+1);
    const int AreaEMEnd = (AreaEMStart+65535);
public:
    explicit ThreadPLC(QObject *parent = nullptr);
    ~ThreadPLC(){stop();}
    virtual void run();

    void _run();
    bool getRunState(){return isRun;}

    bool getConnectState(){
        return isConnected;
    }

    bool setPLCIP(QString Ip){
        if(Kit::isIPValid(Ip)){
            PLC_ip = Ip;
            ToPLCPushBack(CmdPLC(PLC_DISCONNECT));
            return true;
        }
        return false;
    }

    QString getIP(){return PLC_ip;}

    void FromPLCPushBack(CmdPLC cmd){
        std::lock_guard<std::mutex> lck(mtx_FromPLCInfo);
        FromPLCInfo.push_back(cmd);
    }
    size_t FromPLCSize(){
        std::lock_guard<std::mutex> lck(mtx_FromPLCInfo);
        return FromPLCInfo.size();
    }
    CmdPLC FromPLCPopFront()
    {
        std::lock_guard<std::mutex> lck(mtx_FromPLCInfo);
        if(FromPLCInfo.empty()){
            return CmdPLC(0);
        }
        else{
            auto Cmd = FromPLCInfo.front();
            FromPLCInfo.pop_front();
            return Cmd;
        }
    }

    void FromPLCClear()
    {
        std::lock_guard<std::mutex> lck(mtx_FromPLCInfo);
        FromPLCInfo.clear();
    }


    void ToPLCPushBack(CmdPLC cmd){

        std::lock_guard<std::mutex> lck(mtx_ToPLCInfo);
        //如果发现指令相同，并且数据相同，没比较加进去
        bool isSame = false;
        //副本，防止多线程崩溃
        auto Temp = ToPLCInfo;
        for(auto & info : Temp){
            if((PLC_WRITE == cmd.Cmd) &&
                (info.data == cmd.data) &&
                (info.Address == cmd.Address))
            {
                isSame = true;
                break;
            }
        }
        if(isSame){
            return;
        }


        ToPLCInfo.push_back(cmd);
    }



    size_t ToPLCSize(){
        std::lock_guard<std::mutex> lck(mtx_ToPLCInfo);
        return ToPLCInfo.size();
    }

    CmdPLC ToPLCPopFront()
    {
        std::lock_guard<std::mutex> lck(mtx_ToPLCInfo);
        auto Size = ToPLCInfo.size();
        if(Size < 1){
            return CmdPLC(0);
        }
        else{
            auto Cmd = ToPLCInfo.front();
            ToPLCInfo.pop_front();
            return Cmd;
        }
    }

    void ToPLCClear()
    {
        std::lock_guard<std::mutex> lck(mtx_ToPLCInfo);
        ToPLCInfo.clear();
    }

signals:
    void connectState(int);
    void dataReady(QVector<unsigned short>, int,const char *);
public slots:
    void stop(){isRun = false;}

protected:
    bool isRun = true;
    bool isConnected = false;
    QString PLC_ip = "192.168.1.1";
    int host = 5000;
    std::list<CmdPLC> FromPLCInfo,ToPLCInfo;
    std::mutex mtx_ToPLCInfo, mtx_FromPLCInfo;
};

#endif // THREADPLC_H
