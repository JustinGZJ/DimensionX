#ifndef KIT_H
#define KIT_H

#include <QString>

#if defined(DIMENSIONPLC_LIBRARY)
#define DIMENSIONPLC_EXPORT Q_DECL_EXPORT
#else
#define DIMENSIONPLC_EXPORT Q_DECL_IMPORT
#endif

#define ROBOT_OP_NONE 0
#define ROBOT_OP_JOG 1
#define ROBOT_OP_REMOTE 2
#define ROBOT_OP_MOVE 7
#define ROBOT_OP_SETSPEED 8
#define ROBOT_OP_MOVJ 9
#define ROBOT_OP_SETREMOTE 10
#define ROBOT_OP_RUN 11
#define ROBOT_OP_BASEPOINT 12

#define PLC_WRITE 3
#define PLC_READ 4
#define PLC_CONNECT 5
#define PLC_DISCONNECT 6

struct CmdPLC{
public:
    CmdPLC(int cmd, std::string append = "", std::vector<double>point={}){
        Cmd = cmd;
        AppendInfo = append;
        TargetPoint = point;
    }
    int Cmd = 0;

    std::string AppendInfo;
    std::vector<unsigned short> data;
    std::vector<double> TargetPoint;
    //mc的datalen short为单位
    //datalen = data.size();
    int NeedBack = 0;
    int DataLen = 30;
    int Address = 100;
    int isDebug = 0;
};



class Kit
{
public:
    Kit();
    static bool isIPValid(const QString& ipString);
};

#endif // KIT_H
