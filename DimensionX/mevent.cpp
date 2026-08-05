#include "mevent.h"
#include "machine.h"
#include "process.h"
#include "windows.h"
#include <iostream>


MEvent::MEvent():
    state(0)
{
    //evt = ::CreateEventW(FALSE,TRUE,FALSE,nullptr);
    evt = ::CreateEventW(nullptr,1,0,nullptr);
    ::ResetEvent(evt);
}
const HANDLE &MEvent::get(){return evt;}

int MEvent::SetEvent()
{
    std::lock_guard<std::mutex> lck(mtx);
    timeStampEvt = clock64();
    ::SetEvent(evt);
    return (state = 1);
}

int MEvent::ResetEvent(){std::lock_guard<std::mutex> lck(mtx);::ResetEvent(evt);return (state = 0);}

int &MEvent::State() { return state; }

bool MEvent::setIndex(int _index){
    std::lock_guard<std::mutex> lck(mtx);
    if(state)
    {
        std::cout << "can not set index when MEvent is in running" <<std::endl;
        return false;
    }
    index = _index;
    return true;
}


bool MEvent::setExtraData(int _extraData, int _extraData1)
{
    std::lock_guard<std::mutex> lck(mtx);
    if(state)
    {
        std::cout << "can not set index when MEvent is in running" <<std::endl;
        return false;
    }
    extraData =  _extraData;
    extraData1 = _extraData1;
    return true;
}
