#ifndef MACHINE_H
#define MACHINE_H

#include "wrapmat.h"
#include "camera.h"
#include <atomic>
/*
stored all of data thosre relation this machine

*/


#define MACHINE_CHANNEL 2
#define PLCCH1INFOADD 4600
#define PLCCH1RESLADD 4607
#define PLCCH1DATAADD 1000

#define PLCCH2INFOADD 8600
#define PLCCH2RESLADD 8607
#define PLCCH2DATAADD 5000

#define PLCHEARTBEAT  4609


#define BUFFER_MAX 1200
#define RECHECK_MAX 400

#define isValidMapIdx(x)  ((0==x)||(1==x))

#define CHECK_INDEX(x) {if(x) x=1;}
#define CHECK_MAPIDX(x) {if(0!=x)x=1;}

#define HAS_MASK(x,y)  (0!=(x&y))


extern bool globalStop;
extern long long clock64();
extern long long getCurrentTimestampMs();
extern std::string timestampToString(long long timestamp);

class Machine
{
public:

    struct CheckPoint{
    public:
        CheckPoint(float _x, float _y, int _snapIdx){
            x = _x;
            y = _y;
            SnapIndex = _snapIdx;
        }
        float x = 0.0;
        float y = 0.0;
        int SnapIndex = 0;
        //插补方式
        int mutype = 0;
    };

    template<typename T = Machine>
    static T * Ins()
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



    //缓存应该检测的点位,比如检测第1一个点
    //std::vector<int> ShouldCheckIndex;
    std::vector<int> CurrentCheckIndex;

#if 1
    //缓存应该检测的点位目标位置
    std::vector<float> PLCBuffDestX;
    std::vector<float> PLCBuffDestY;
#endif

    std::vector<int> PLCBuffCheckResult;
    int PLCTirggerIndex[MACHINE_CHANNEL] = {0, 0};
    int PLCToCheck[MACHINE_CHANNEL] = {0, 0};
    int PLCRunning[MACHINE_CHANNEL] = {0, 0};

    //闪烁当前应该检测的点
    std::vector<int> CurrentPointIndex;

    //用于显示当前位置的
    std::vector<long long> AxisX;
    std::vector<long long> AxisY;

    //用于显示偏移位置的
    std::vector<float> OffsetX;
    std::vector<float> OffsetY;

    //用于显示当前位置的
    std::vector<float> CurrentX;
    std::vector<float> CurrentY;

    std::vector<short> isOver;

    ThreadCamera threadCamera[MACHINE_CHANNEL];
    //用于缓存测试结果的
    std::vector<WrapMat> ResultInfoBuffer[MACHINE_CHANNEL];//, Ch2ResutInfo;
    //用于缓存存储结果的
    std::mutex mtxSave;
    std::list<WrapMat> listToSave;

    std::vector<short> ChPtsData[MACHINE_CHANNEL];
    std::atomic<int> isUpdatePath[MACHINE_CHANNEL] = {1, 1};
   // std::atomic<int> CheckResult[MACHINE_CHANNEL] = {0, 0};
    std::atomic<int> RunntingState[MACHINE_CHANNEL] = {0, 0};
    std::atomic<int> ContinueSnap[MACHINE_CHANNEL] = {0, 0};

    Machine();
    void Clear()
    {
        for(int i = 0; i < MACHINE_CHANNEL; i++)     {
            ResultInfoBuffer[i].clear();
        }
        listToSave.clear();
    }
};

#endif // MACHINE_H
