#ifndef PCH_H
#define PCH_H
#include <cfloat>
#include <iostream>

//    LPSECURITY_ATTRIBUTES
#include <QVector>
#include <QWheelEvent>
#include <QKeyEvent>
#include <QDebug>
#include <QWidget>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollBar>
#include <QGraphicsItem>
#include <QPainter>
#include <QPainterPath>
#include <QStyleOptionGraphicsItem>
#include <QGraphicsSceneMouseEvent>
#include <QGraphicsObject>
#include <QToolBar>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QAction>
#include <QPushButton>
#include <QFileDialog>
#include <QTimer>
#include <QMessageBox>
#include <QProcess>
#include <QGraphicsView>
#include <QHeaderView>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonValue>
#include "opencv.hpp"
#include <HalconCpp.h>

#include "jsonConfig.h"
#include "formhistory.h"
#include "tools.h"
#define THROW(x) throw std::exception((std::string("DimX Error ") + __func__ + " at line " + std::to_string(__LINE__) + ": " + x).c_str())
#endif // PCH_H
