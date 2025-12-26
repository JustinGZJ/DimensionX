QT += widgets

TEMPLATE = lib
DEFINES += DIMENSIONPLC_LIBRARY

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    dimensionplc.cpp \
    formplc.cpp \
    kit.cpp \
    mevent.cpp \
    threadplc.cpp

HEADERS += \
    DimensionPLC_global.h \
    dimensionplc.h \
    formplc.h \
    kit.h \
    mevent.h \
    threadplc.h

# Default rules for deployment.
unix {
    target.path = /usr/lib
}
!isEmpty(target.path): INSTALLS += target

FORMS += \
    formplc.ui


LIBS += -L$$PWD/../third_party/MSerialsPLC\
       -lMSerialsPLC

