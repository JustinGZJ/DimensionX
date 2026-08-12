QT       += core gui
QT       += sql

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

DEFINES += USE_QT
CONFIG += c++17
CONFIG += precompile_header
PRECOMPILED_HEADER = pch.h
# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

#CONFIG += console

SOURCES += \
    camera.cpp \
    comboboxdelegate.cpp \
    cvalgrothim.cpp \
    ledcoreinspection.cpp \
    dialogdxffileparameter.cpp \
    dialogvalidpassword.cpp \
    dimxmachine.cpp \
    dx_iface.cpp \
    formdxffile.cpp \
    formdxffilectrlpannel.cpp \
    formdxflayout.cpp \
    formhistory.cpp \
    graphicsitem.cpp \
    machine.cpp \
    main.cpp \
    mainwindow.cpp \
    mesparser.cpp \
    mevent.cpp \
    modbustcpserver.cpp \
    mtablewidget.cpp \
    sqlite.cpp \
    threadsaveimage.cpp \
    tools.cpp \
    widgets/dialogsettingcheckleak.cpp \
    widgets/formcameradisplay.cpp \
    widgets/formcameralayout.cpp \
    widgets/formcamerapannel.cpp \
    widgets/formcct.cpp \
    widgets/forminspectcam.cpp \
    widgets/forminspecteditarea.cpp \
    widgets/forminspectlayout.cpp \
    widgets/formlayerselection.cpp \
    widgets/formmotionlayout.cpp \
    widgets/formmotionpannel.cpp \
    widgets/formsettinglayout.cpp \
    widgets/hallabel.cpp \
    widgets/mlistwidget.cpp \
    wrapmat.cpp

HEADERS += \
    Singleton.h \
    Style.h \
    camera.h \
    comboboxdelegate.h \
    cvalgrothim.h \
    ledcoreinspection.h \
    dialogdxffileparameter.h \
    dialogvalidpassword.h \
    dimxmachine.h \
    formdxffile.h \
    formdxffilectrlpannel.h \
    formdxflayout.h \
    formhistory.h \
    graphicsitem.h \
    jsonConfig.h \
    machine.h \
    mainwindow.h \
    mesparser.h \
    mevent.h \
    modbustcpserver.h \
    mtablewidget.h \
    pch.h \
    sqlite.h \
    threadsaveimage.h \
    tools.h \
    widgets/HALKit.h \
    widgets/dialogsettingcheckleak.h \
    widgets/formcameradisplay.h \
    widgets/formcameralayout.h \
    widgets/formcamerapannel.h \
    widgets/formcct.h \
    widgets/forminspectcam.h \
    widgets/forminspecteditarea.h \
    widgets/forminspectlayout.h \
    widgets/formlayerselection.h \
    widgets/formmotionlayout.h \
    widgets/formmotionpannel.h \
    widgets/formsettinglayout.h \
    widgets/hallabel.h \
    widgets/mlistwidget.h \
    wrapmat.h \
    wrapmat.h

FORMS += \
    dialogdxffileparameter.ui \
    dialogvalidpassword.ui \
    formdxffile.ui \
    formdxffilectrlpannel.ui \
    formdxflayout.ui \
    formhistory.ui \
    mainwindow.ui \
    widgets/dialogsettingcheckleak.ui \
    widgets/formcameradisplay.ui \
    widgets/formcameralayout.ui \
    widgets/formcamerapannel.ui \
    widgets/formcct.ui \
    widgets/forminspectcam.ui \
    widgets/forminspecteditarea.ui \
    widgets/forminspectlayout.ui \
    widgets/formlayerselection.ui \
    widgets/formmotionlayout.ui \
    widgets/formmotionpannel.ui \
    widgets/formsettinglayout.ui


QMAKE_CXXFLAGS_RELEASE = $$QMAKE_CFLAGS_RELEASE_WITH_DEBUGINFO
QMAKE_LFLAGS_RELEASE = $$QMAKE_LFLAGS_RELEASE_WITH_DEBUGINFO


INCLUDEPATH += D:/ThirdParty/opencv/build/include/opencv2\
 D:/ThirdParty/opencv/build/include\
 D:/ThirdParty/halcon24/include\
 D:/ThirdParty/halcon24/include/halconcpp

INCLUDEPATH += $$PWD/../third_party/libdxfrw/src\
 $$PWD/../third_party/libdxfrw/src/intern

LIBS += -L$$PWD/../third_party/libdxfrw\
       -llibdxfrw

LIBS += -L$$PWD/../third_party\
       -lWidgetCAD\
       -lSerialPortEx

LIBS += -L$$PWD/../third_party/zeromq\
       -llibzmq-v142-mt-4_3_4

LIBS += -L$$PWD/../third_party/DimensionCamera\
       -lDimensionCamera

LIBS += -L$$PWD/../third_party/VinoRT\
        -lVinoRT

LIBS += -L$$PWD/../third_party/MSerialsPLC\
       -lMSerialsPLC\
       -lDimensionPLC


QT += openglwidgets

RC_ICONS=main.ico

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

DISTFILES += \
    main.ico
