#ifndef SINGLETON_H
#define SINGLETON_H

#include <mutex>

#define DECLARE_SHARE(Class)\
private:\
static Class * m_ins = nullptr;\
public:\
static Class * Ins(){\
static Class * t = nullptr;\
static std::mutex mtx;\
if(nullptr == t){\
std::lock_guard<std::mutex> lck(mtx);\
if(nullptr == t){\
t = new Class;\
}\
}\
return t;\
}



#define SINGLETON(Class) \
public:\
template<typename _T = Class>\
    static _T * Ins(){\
        static _T * t = nullptr;\
        static std::mutex mtx;\
        if(nullptr == t){\
            std::lock_guard<std::mutex> lck(mtx);\
            if(nullptr == t){\
                t = new _T;\
        }\
    }\
        return t;\
}





#endif // SINGLETON_H
