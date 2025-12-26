#ifndef MEVENT_H
#define MEVENT_H

#include <mutex>
#include <string>


class MEvent
{
private:
    typedef void* HANDLE;
    std::mutex mtx;
    HANDLE evt;
    int state;
    std::string SubCommand;
    int index = 0;
public:
    MEvent();
    const HANDLE &get();//{return evt;}
    int SetEvent();// {std::lock_guard<std::mutex> lck(mtx);::SetEvent(evt);return (state = 1);}
    int ResetEvent();//{std::lock_guard<std::mutex> lck(mtx);::ResetEvent(evt);return (state = 0);}
    int &State();
    //append command use, normally ,ignored
    void setCommand(std::string s) {SubCommand = s;}
    std::string getCommand(){return SubCommand;}
    //-1 donoting -2 check and save image,  bigger than 0 is send to plc data
    bool setIndex(int _index = -1);
    int getIndex(){return index;}
};

#endif // MEVENT_H
