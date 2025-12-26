#include "pch.h"
#include "canvasview.h"
#include "ShapeDefine.h"
#include "graphicsitem.h"
#include <QDebug>
#include <QGraphicsRectItem>
#include <QGraphicsPolygonItem>
#include <QtOpenGLWidgets/qopenglwidget.h>


#define VIEW_CENTER viewport()->rect().center()
#define VIEW_WIDTH  viewport()->rect().width()
#define VIEW_HEIGHT viewport()->rect().height()


#define AUX_NONE 0
#define AUX_OUTER 1
#define AUX_PATH 2
#define AUX_DOT 3

CanvasView::CanvasView(QWidget *parent, bool enableOpenGL)
    : QGraphicsView(parent),
    m_translateButton(Qt::LeftButton),
    m_translateSpeed(1.0),
    m_zoomDelta(0.1),
    m_bMouseTranslate(false),
    m_scale(1.0)
{
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setCursor(Qt::PointingHandCursor);
    setRenderHint(QPainter::Antialiasing);
    setOptimizationFlag(QGraphicsView::DontAdjustForAntialiasing, true);

    setSceneRect(INT_MIN/2, INT_MIN/2, INT_MAX, INT_MAX);
    centerOn(0, 0);
    setAcceptDrops(true);

    ImageFileType.append(".jpg");
    ImageFileType.append(".bmp");
    ImageFileType.append(".png");

    //use opengl to acclerate program
    //bug if enabled, it will show error
    glWidget = new QOpenGLWidget();
    if(enableOpenGL)
    {
#if 1
        try{
            this->setViewport(glWidget);
            QSurfaceFormat fmt;
            fmt.setSamples(8);
            glWidget->setFormat(fmt);
        }
        catch(std::exception & e)
        {
            (void)e;
        }
#else
        if(gLWidget->isValid()){
            this->setViewport(gLWidget);
            QSurfaceFormat fmt;
            fmt.setSamples(8);
            gLWidget ->setFormat(fmt);
            qDebug() <<"use opengl to acceralte";
        }else{
            qDebug() <<"opengl is invalid";
        }
#endif
    }
}


void CanvasView::setUID(int uid)
{
    _uid = uid;
}

int CanvasView::UID(){
    return _uid;
}

QVariant CanvasView::data(int key) const{
    return _data[key];
}

void CanvasView::setData(int key, const QVariant &value)
{
    _data[key] = value;
}

void CanvasView::keyPressEvent(QKeyEvent *event)
{
    if (event->modifiers() == (Qt::ShiftModifier | Qt::ControlModifier) && event->key() == Qt::Key_C)
    {
        qDebug()<<"ShiftKey + controlKey + C";
        fitInViewEx(FitedView);
        return;
    }
}

void CanvasView::mouseMoveEvent(QMouseEvent *event){
    switch(InterAction)
    {
    case ACT_MOVING:
    {
        QPoint delta = event->pos() - m_lastMousePos;
        horizontalScrollBar()->setValue(horizontalScrollBar()->value() - delta.x());
        verticalScrollBar()->setValue(verticalScrollBar()->value() - delta.y());
        m_lastMousePos = event->pos();
    }
    break;
    }
}

void CanvasView::mousePressEvent(QMouseEvent *event){
    QGraphicsView::mousePressEvent(event);
    m_lastMousePos = event->pos();
    switch (event->button()) {
    case Qt::LeftButton:
    {
#if 0
        if(nullptr != currentCanvasSelected){
            int id = (int)_uid;
            currentCanvasSelected(&id);
        }
#else
     activated(_uid);
#endif
    }
    break;
    case Qt::MiddleButton:
        InterAction = ACT_MOVING;
        break;
    case Qt::RightButton:
    {

        {
            switch (InterAction) {
            case ACT_NONE:
            {
                QGraphicsItem *item = itemAt(event->pos());
                if(item){
                    UserItemInfo uii;
                    uii.index = item->data(USERINFO_INDEX).toInt();
                    uii.redirectIndex = item->data(USERINFO_REDIRECTIDX).toInt();
                    uii.uid = item->data(USERINFO_UID).toInt();
                    uii.source = 0x2;
                    emit itemActivated(0x2,uii);
                }
            }
                break;
            default:
                break;
            }
        }
    }
    break;
    case (Qt::LeftButton | Qt::RightButton):
    default:
        break;
    }
}

void CanvasView::mouseReleaseEvent(QMouseEvent *event){
    InterAction = ACT_NONE;
    switch (event->button()) {
    case Qt::LeftButton:
    {
        for (QGraphicsItem *item : scene()->items())
        {
            item->setSelected(false);
        }
    }
    break;
    case Qt::MiddleButton:
        break;
    case Qt::RightButton:
        break;

    default:
        break;
    }
    QGraphicsView::mouseReleaseEvent(event);
}

void CanvasView::wheelEvent(QWheelEvent *event){
    QPoint scrollAmount = event->angleDelta();
    scrollAmount.y() > 0 ? zoomIn() : zoomOut();
}

void CanvasView::paintEvent(QPaintEvent *event){
    return QGraphicsView::paintEvent(event);
}

void CanvasView::zoomIn()
{
    zoom(static_cast<float>(1 + m_zoomDelta));
}

void CanvasView::zoomOut()
{
    zoom(static_cast<float>(1 - m_zoomDelta));
}

void CanvasView::zoom(float scaleFactor)
{
    qreal factor = transform().scale(static_cast<qreal>(scaleFactor), static_cast<qreal>(scaleFactor)).mapRect(QRectF(0, 0, 1, 1)).width();
    if ((factor < 0.02) || (factor > 100.0))
        return;
    scale(static_cast<qreal>(scaleFactor), static_cast<qreal>(scaleFactor));
    m_scale *= static_cast<qreal>(scaleFactor);
}

void CanvasView::translate(QPointF delta)
{
    delta *= m_scale;
    delta *= m_translateSpeed;
    setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    QPoint newCenter(static_cast<int>(VIEW_WIDTH / 2 - delta.x()),  static_cast<int>(VIEW_HEIGHT / 2 - delta.y()));
    centerOn(mapToScene(newCenter));
    setTransformationAnchor(QGraphicsView::AnchorViewCenter);
}

void CanvasView::fitInViewEx(QRectF fit,bool isUpdateFitView, Qt::AspectRatioMode mode) {
    if(fit.width() < 1) return;
    if(isUpdateFitView){
        FitedView  = fit;
    }
    return QGraphicsView::fitInView(fit,mode);
}

QRectF CanvasView::getFitView() const
{
    return FitedView;
}

//计算两条线的交点
QPointF calculateIntersection(const QLineF& line1, const QLineF& line2) {
    qreal x1 = line1.x1();
    qreal y1 = line1.y1();
    qreal x2 = line1.x2();
    qreal y2 = line1.y2();

    qreal x3 = line2.x1();
    qreal y3 = line2.y1();
    qreal x4 = line2.x2();
    qreal y4 = line2.y2();

    qreal x = ((x1*y2 - y1*x2)*(x3 - x4) - (x1 - x2)*(x3*y4 - y3*x4)) / ((x1 - x2)*(y3 - y4) - (y1 - y2)*(x3 - x4));
    qreal y = ((x1*y2 - y1*x2)*(y3 - y4) - (y1 - y2)*(x3*y4 - y3*x4)) / ((x1 - x2)*(y3 - y4) - (y1 - y2)*(x3 - x4));

    return QPointF(x, y);
}

std::vector<QLineF> CanvasView::find2VerticalAnd2Horizental(std::vector<QLineF> & lines){
    std::vector<QLineF> resultLines;
    QLineF topHorizontalLine;
    QLineF bottomHorizontalLine;
    QLineF leftVerticalLine;
    QLineF rightVerticalLine;

    for (const QLineF& line : lines) {
        qreal dx = qAbs(line.x2() - line.x1());
        qreal dy = qAbs(line.y2() - line.y1());

        if (dx > dy) {
            // Horizontal line
            if (line.y1() < topHorizontalLine.y1() || topHorizontalLine.isNull()) {
                topHorizontalLine = line;
            }
            if (line.y1() > bottomHorizontalLine.y1() || bottomHorizontalLine.isNull()) {
                bottomHorizontalLine = line;
            }
        } else if (dy > dx) {
            // Vertical line
            if (line.x1() < leftVerticalLine.x1() || leftVerticalLine.isNull()) {
                leftVerticalLine = line;
            }
            if (line.x1() > rightVerticalLine.x1() || rightVerticalLine.isNull()) {
                rightVerticalLine = line;
            }
        }
    }

    if (!topHorizontalLine.isNull()) {
        resultLines.push_back(topHorizontalLine);
    }
    if (!bottomHorizontalLine.isNull()) {
        resultLines.push_back(bottomHorizontalLine);
    }
    if (!leftVerticalLine.isNull()) {
        resultLines.push_back(leftVerticalLine);
    }
    if (!rightVerticalLine.isNull()) {
        resultLines.push_back(rightVerticalLine);
    }

    return resultLines;
}

void CanvasView::showCadElement(float Radius)
{
    if(cadFile.getFileState()){
        SortedItem.clear();
        UnsortedItem.clear();
        lineSegments.clear();
        scene()->clear();
        float Minx = FLT_MAX, Miny = FLT_MAX, Minz = FLT_MAX;
        float Maxx = -FLT_MAX, Maxy = -FLT_MAX, Maxz = -FLT_MAX;

        int itemIndex = 0;
        int DotIndex = 0;
        auto blocks = cadFile.getRawData()->mBlock->ent;
        for (auto iter = blocks.begin(); iter != blocks.end(); iter++)
        {
            auto EType = (*iter)->eType;
            auto entity = *iter;
            //auto name = magic_enum::enum_name(EType);
            int indexOfColor = cadFile.findIndexOfColorByEntity(*iter);
            auto color = cadFile.getColorByIndex(indexOfColor);
            auto layername = QString::fromStdString(cadFile.findLayerNameByEntity(*iter));

            QPen ptpen;
            ptpen.setColor(QColor(color.r,color.g,color.b));
            ptpen.setWidth(1.1);
            ptpen.setCosmetic(true);

            switch(EType)
            {
                //include rectangle
            case DRW::LWPOLYLINE:
            {
                auto polyline = dynamic_cast<DRW_LWPolyline*>( *iter);
                QPolygonF poly;
                for( auto & pt : polyline->vertlist){
                    if(isInvAxisY){
                        poly.append(QPointF(pt->x, -(pt->y)));
                    }
                    else
                    {
                        poly.append(QPointF(pt->x, pt->y));
                    }
                }
                ptpen.setColor(QColor(color.r,color.g,color.b));
                auto item = new GraphicsPolygonItem(poly);
                //用户定义，强制默认为红色
                ptpen.setColor(QColor(255,32,32));
                item->setData(USERINFO_UID, QString::number(itemIndex++));
                item->setData(USERINFO_ISVALID, QString::number(1));
                item->setData(USERINFO_SHAPE, QString(typeid(GraphicsPolygonItem).name()));
                item->setData(USERINFO_LAYER_NAME, layername);
                item->setData(USERINFO_COLOR_NAME, QString::number(indexOfColor));
                item->setData(USERINFO_AUX, QString::number(AUX_OUTER));

                item->setPen(ptpen);
                scene()->addItem(item);
                item->stackBefore(scene()->items().last());

                for (size_t i = 0; i < polyline->vertlist.size() - 1; i++) {
                    auto & startVertex = polyline->vertlist[i];
                    auto & endVertex = polyline->vertlist[i + 1];

                    QPointF startPoint(startVertex->x, startVertex->y);
                    QPointF endPoint(endVertex->x, endVertex->y);

                    QLineF lineSegment(startPoint, endPoint);
                    lineSegments.push_back(lineSegment);
                }
                auto polySize = polyline->vertlist.size();
                if(polySize > 2){
                    auto & startVertex = polyline->vertlist[polySize-1];
                    auto & endVertex = polyline->vertlist[0];

                    QPointF startPoint(startVertex->x, startVertex->y);
                    QPointF endPoint(endVertex->x, endVertex->y);

                    QLineF lineSegment(startPoint, endPoint);
                    lineSegments.push_back(lineSegment);
                }
                if(lineSegments.size() < 4){
                    lineSegments.clear();
                }
            }
            break;
                //line
            case DRW::LINE:
            {
                auto line = dynamic_cast<DRW_Line*>( *iter);
                QLineF qline;
                if(isInvAxisY){
                    const QPointF pt1(line->basePoint.x,- line->basePoint.y);
                    qline.setP1(pt1);
                    const QPointF pt2(line->secPoint.x,- line->secPoint.y);
                    qline.setP2(pt2);
                }
                else
                {
                    const QPointF pt1(line->basePoint.x, line->basePoint.y);
                    qline.setP1(pt1);
                    const QPointF pt2(line->secPoint.x, line->secPoint.y);
                    qline.setP2(pt2);
                }
                auto item = new GraphicsLineItem(qline);
                //用户定义，强制默认为红色
                ptpen.setColor(QColor(255,32,32));
                item->setData(USERINFO_UID, QString::number(itemIndex++));
                item->setData(USERINFO_ISVALID, QString::number(1));
                item->setData(USERINFO_SHAPE, QString(typeid(GraphicsLineItem).name()));
                item->setData(USERINFO_LAYER_NAME, layername);
                item->setData(USERINFO_COLOR_NAME, QString::number(indexOfColor));
                item->setData(USERINFO_AUX, QString::number(AUX_OUTER));

                item->setPen(ptpen);
                scene()->addItem(item);
                item->stackBefore(scene()->items().last());

                const QPointF pt1(line->basePoint.x, line->basePoint.y);
                qline.setP1(pt1);
                const QPointF pt2(line->secPoint.x, line->secPoint.y);
                qline.setP2(pt2);
                lineSegments.push_back(qline);
            }
            break;
                //circle
            case DRW::CIRCLE:
            {
                //默认黄色
                auto circle = dynamic_cast<DRW_Circle*>( *iter);
                double x = circle->basePoint.x;
                double y = circle->basePoint.y;
                double z = circle->basePoint.z;
                double OrgRadius = circle->radious;

                if(Minx > x){
                    Minx = x;
                }
                if(Maxx < x){
                    Maxx = x;
                }
                if(Miny > y){
                    Miny = y;
                }
                if(Maxy < y){
                    Maxy = y;
                }
                if(Minz > z){
                    Minz = z;
                }
                if(Maxz < z){
                    Maxz = z;
                }

                if(isInvAxisY){
                    y = 0-y;
                }
                auto item = new GraphicsDotItem(x,y,Radius, OrgRadius);
                //用户定义，强制默认为黄色
                ptpen.setColor(QColor(255,255,32));
                item->setData(USERINFO_UID, QString::number(itemIndex));
                item->setData(USERINFO_ISVALID, QString::number(1));
                item->setData(USERINFO_SHAPE, QString(typeid(GraphicsDotItem).name()));
                item->setData(USERINFO_LAYER_NAME, layername);
                item->setData(USERINFO_COLOR_NAME, QString::number(indexOfColor));
                item->setData(USERINFO_POINTX, QString::number(x));
                item->setData(USERINFO_POINTY, QString::number(circle->basePoint.y));
                item->setData(USERINFO_POINTZ, QString::number(z));
                // 2. 获取扩展数据 (XDATA)
                if (!entity->extData.empty()) {
                    for (size_t i = 0; i < entity->extData.size(); i++) {
                        auto data = entity->extData.at(i);
                        switch(data->code()){
                        case USERINFO_RX:
                            item->setData(USERINFO_RX, QString::number(data->content.d));
                            break;
                        case USERINFO_RY:
                            item->setData(USERINFO_RY, QString::number(data->content.d));
                            break;
                        default:
                            break;
                        }
                        qDebug() << "load data type is " << data->type();
                    }
                }
                else{
                    qDebug() << "failed item data";
                }

                item->setPen(ptpen);
                item->setBrush(QBrush(QColor(255,255,32)));
                scene()->addItem(item);

                UnsortedItem.push_back(item);

                item->stackBefore(scene()->items().first());
                item->popMenu = [=](int phase, UserItemInfo uii){
                    uii.index = DotIndex;
                    uii.shapeName = typeid(GraphicsDotItem).name();
                    emit itemActivated(phase, uii);
                };
                DotIndex++;
                itemIndex++;
            }
            break;
                //s plinge
            case DRW::SPLINE:
                break;
                //ellipse
            case DRW::ELLIPSE:
                break;
            case DRW::POINT:
            {
                auto point = dynamic_cast<DRW_Point*>( *iter);
                double x = point->basePoint.x;
                double y = point->basePoint.y;
                double z = point->basePoint.z;

                if(Minx > x){
                    Minx = x;
                }
                if(Maxx < x){
                    Maxx = x;
                }
                if(Miny > y){
                    Miny = y;
                }
                if(Maxy < y){
                    Maxy = y;
                }

                if(Minz > z){
                    Minz = z;
                }
                if(Maxz < z){
                    Maxz = z;
                }

                if(isInvAxisY){
                    y = 0-y;
                }
                auto item = new GraphicsDotItem(x,y,Radius);
                //用户定义，强制默认为黄色
                ptpen.setColor(QColor(255,255,32));
                item->setData(USERINFO_UID, QString::number(itemIndex));
                item->setData(USERINFO_ISVALID, QString::number(1));
                item->setData(USERINFO_SHAPE, QString(typeid(GraphicsDotItem).name()));
                item->setData(USERINFO_LAYER_NAME, layername);
                item->setData(USERINFO_COLOR_NAME, QString::number(indexOfColor));

                item->setData(USERINFO_POINTX, QString::number(x));
                item->setData(USERINFO_POINTY, QString::number(point->basePoint.y));
                item->setData(USERINFO_POINTZ, QString::number(z));

                // 2. 获取扩展数据 (XDATA)
                if (!entity->extData.empty()) {
                    for (size_t i = 0; i < entity->extData.size(); i++) {
                        auto data = entity->extData.at(i);
                        switch(data->code()){
                        case USERINFO_RX:
                            item->setData(USERINFO_RX, QString::number(data->content.d));
                            break;
                        case USERINFO_RY:
                            item->setData(USERINFO_RY, QString::number(data->content.d));
                            break;
                        default:
                            break;
                        }

                        qDebug() << "point load data type is " << data->type();
                    }
                }
                else{
                    qDebug() << "failed point item data";
                }

                item->setPen(ptpen);
                item->setBrush(QBrush(QColor(255,255,32)));
                scene()->addItem(item);
                UnsortedItem.push_back(item);

                item->stackBefore(scene()->items().first());
                item->popMenu = [=](int phase, UserItemInfo uii){
                    uii.index = DotIndex;
                    uii.shapeName = typeid(GraphicsDotItem).name();
                    uii.source = 0x1;
                    emit itemActivated(phase, uii);
                };
                DotIndex++;
                itemIndex++;
            }
            break;
            case DRW::VIEWPORT:
                break;
            }
        }


        MaxX = Maxx;
        MinX = Minx;
        MaxY = Maxy;
        MinY = Miny;
        MaxZ = Maxz;
        MinZ = Minz;

        std::cout << "maxX: " << MaxX << " MinX: "<< MinX << std::endl;


        //找到四条线的焦点，并且计算出焦点，并放入CornerPoints里面
        auto lines = find2VerticalAnd2Horizental(lineSegments);
        CornerPoints.clear();
        if(lines.size() != 4){
            CornerPoints.push_back(QPointF(Minx,Miny));
            CornerPoints.push_back(QPointF(Maxx,Miny));
            CornerPoints.push_back(QPointF(Minx,Maxy));
            CornerPoints.push_back(QPointF(Maxx,Maxy));
        }
        else
        {
            auto topLine = lines.at(0);
            auto bottomLine = lines.at(1);
            auto leftLine = lines.at(2);
            auto rightLine = lines.at(3);
            //计算出top bootomline 交点， topline rightline 交点， bottomline leftline交点和bottomline rightline交点
            QPointF topLeftIntersection;
            QPointF topRightIntersection;
            QPointF bottomLeftIntersection;
            QPointF bottomRightIntersection;

            topLeftIntersection = calculateIntersection(topLine, leftLine);
            topRightIntersection = calculateIntersection(topLine, rightLine);
            bottomLeftIntersection = calculateIntersection(bottomLine, leftLine);
            bottomRightIntersection = calculateIntersection(bottomLine, rightLine);

            CornerPoints.push_back(topLeftIntersection);
            CornerPoints.push_back(topRightIntersection);
            CornerPoints.push_back(bottomLeftIntersection);
            CornerPoints.push_back(bottomRightIntersection);
        }

        QPointF BottomRight = CornerPoints.at(3);
        QPointF TopLeft = CornerPoints.at(0);
        double MapW = abs(BottomRight.x() - TopLeft.x());
        double MapH = abs(BottomRight.y() - TopLeft.y());
        double Sx = 1.0 * (1.0*TopLeft.x() + 0.0*BottomRight.x());
        double Sy = 1.0 * (0.0*TopLeft.y() + 1.0*BottomRight.y());
        if(isInvAxisY)
        {
            FitedView.setRect(Sx, -Sy, MapW, MapH);
        }
        else{
            FitedView.setRect(Sx, Sy, MapW, MapH);
        }

        int i = 0;
        for(auto & cp : CornerPoints)
        {
            QPen ptpen;
            float cx = cp.x();
            float cy = -cp.y();
            float radius = 8.0;
            QPointF tl,tr,bl,br;
            tl.setX(cx - radius);
            tl.setY(cy - radius);

            tr.setX(cx + radius);
            tr.setY(cy - radius);

            br.setX(cx + radius);
            br.setY(cy + radius);

            bl.setX(cx - radius);
            bl.setY(cy + radius);

            QColor color;
            switch(i)
            {
            case 0:
                color = QColor(255,0,0);
                break;
            case 1:
                color = QColor(255,255,0);
                break;
            case 2:
                color = QColor(0,0,255);
                break;
            case 3:
                color = QColor(0,255,255);
                break;
            }

            ptpen.setColor(color);
            {
                QLineF line(tr,bl);
                auto item = new QGraphicsLineItem(line);
                item->setPen(ptpen);
                item->setData(USERINFO_AUX,QString::number(AUX_OUTER));
                scene()->addItem(item);
            }
            {
                QLineF line(tl,br);
                auto item = new QGraphicsLineItem(line);
                item->setPen(ptpen);
                item->setData(USERINFO_AUX,QString::number(AUX_OUTER));
                scene()->addItem(item);
            }
            i++;
        }
        //444行的注释 完成代码
    }
}

void CanvasView::showAlgrothimPath()
{
    if(!SortedItem.empty())
    {
        //delete path before
        auto itItems = scene()->items();
        for(auto & item: itItems){
            if(AUX_PATH == item->data(USERINFO_AUX).toString().toInt()){
                scene()->removeItem(item);
                delete item;
            }
        }
        for(size_t i = 0; i < SortedItem.size() - 1; i++){
            try{
                double startX = SortedItem.at(i)->data(USERINFO_POINTX).toDouble();
                double startY = SortedItem.at(i)->data(USERINFO_POINTY).toDouble();
                double endX = SortedItem.at(i+1)->data(USERINFO_POINTX).toDouble();
                double endY = SortedItem.at(i+1)->data(USERINFO_POINTY).toDouble();
                if(isInvAxisY){
                    startY = 0 - startY;
                    endY = 0 - endY;
                }
                QLineF line(QPointF(startX, startY), QPointF(endX, endY));
                auto item = new GraphicsLineItem(line);
                item->setPen(QPen(Qt::white, 1.0, Qt::SolidLine, Qt::SquareCap, Qt::BevelJoin));
                item->setData(USERINFO_SHAPE, QString(typeid(GraphicsLineItem).name()));
                item->isValid = false;
                item->setData(USERINFO_AUX,QString::number(AUX_PATH));
                scene()->addItem(item);
                // item->show();
                item->stackBefore(scene()->items().last());
            } catch(std::exception & e){
                (void)e;
            }
        }
        scene()->update();
    }
}

bool CanvasView::loadFile(std::string fileName)
{
    auto isOK = cadFile.readFile(fileName);
    showCadElement();
    return isOK;
}


//这个函数功能是遍历出 items（）里面的数据, 并写入到新的dxf文件中
std::string CanvasView::saveFile(std::string fileName)
{
    /*
保存前需要注意删除以前的数据

int CanvasView::updateDotItem(QList<DotData> dotDatas)

    */

    std::vector<QGraphicsItem*> tempItems;
    for (auto &item : items()) {
        tempItems.push_back(item);
    }
    std::string isOK = "OK";
    auto fData = new dx_data();
    auto v = DRW::AC1032;
    auto binary = false;
    float yScale = isInvAxisY? -1.0 : 1.0;
    qDebug() << "start save item size is  " << items().size();
    try {
        // for (auto &item : items()){
        for (auto it = tempItems.rbegin(); it != tempItems.rend(); ++it) {
            auto &item = *it;
            if (0 != item->data(USERINFO_ISVALID).toInt()) {
                auto layerName = item->data(USERINFO_LAYER_NAME).toString().toStdString();
                auto colorIndex = item->data(USERINFO_COLOR_NAME).toString().toInt();
                auto x = item->data(USERINFO_POINTX).toString().toDouble();
                auto y = item->data(USERINFO_POINTY).toString().toDouble();
                auto z = item->data(USERINFO_POINTZ).toString().toDouble();

                bool isRXValid = false, isRYValid = false;
                auto rx = item->data(USERINFO_RX).toString().toDouble(&isRXValid);
                auto ry = item->data(USERINFO_RY).toString().toDouble(&isRYValid);


                switch (item->type())
                {
                case GraphicsPolygonItem::Type:
                {
                    auto polygonItem = dynamic_cast<GraphicsPolygonItem*>(item);
                    if (polygonItem) {
                        auto polyline = new DRW_LWPolyline();
                        for (auto &point : polygonItem->polygon()) {
                            std::shared_ptr<DRW_Vertex2D> vPoint = std::make_shared<DRW_Vertex2D>(point.x(), 0.0+yScale*point.y(), 0.0);
                            polyline->vertlist.push_back(vPoint);

                        }
                        fData->mBlock->ent.push_back(polyline);
                    }
                }
                break;
                case GraphicsDotItem::Type:
                {
                    auto dotItem = dynamic_cast<GraphicsDotItem*>(item);
                    if (dotItem) {
                        if(dotItem->isDot()){
                            auto point = new DRW_Point();
                            point->basePoint.x = x;
                            point->basePoint.y = y;
                            point->basePoint.z = z;
                            point->color = colorIndex;
                            point->layer = layerName;
                            if(isRXValid && isRYValid){
                                DRW_Variant vrx((int)USERINFO_RX, (double)rx);
                                DRW_Variant vry((int)USERINFO_RY, (double)ry);
                                point->extData.push_back(std::make_shared<DRW_Variant>(vrx));
                                point->extData.push_back(std::make_shared<DRW_Variant>(vry));
                                qDebug() << "save point vrx vry " << rx << " ry " << ry;
                            }

                            // 验证数据是否成功添加
                            qDebug() << "ExtData count:" << point->extData.size();
                            for(const auto& data : point->extData) {
                                qDebug() << "ExtData type:" << data->type()
                                         << "code:" << data->code()
                                         << "value:" << (data->type() == DRW_Variant::DOUBLE ? data->content.d : -1);
                            }

                            fData->mBlock->ent.push_back(point);
                        }
                        else{
                            auto circle = new DRW_Circle();
                            circle->basePoint.x = x;
                            circle->basePoint.y = y;
                            circle->basePoint.z = z;
                            circle->radious = dotItem->getRadius();
                            circle->color = colorIndex;
                            circle->layer = layerName;
                            if(isRXValid && isRYValid){
                                DRW_Variant vrx(USERINFO_RX, (double)rx);
                                DRW_Variant vry(USERINFO_RY, (double)ry);
                                circle->extData.push_back(std::make_shared<DRW_Variant>(vrx));
                                circle->extData.push_back(std::make_shared<DRW_Variant>(vry));
                                qDebug() << "save cirlce vrx vry";
                            }
                            fData->mBlock->ent.push_back(circle);
                        }
                    }
                }
                break;
                case ITEM_SHAPE_CIRCLE:
                {
                    auto circleItem = dynamic_cast<QGraphicsEllipseItem*>(item);
                    if (circleItem) {
                        auto circle = new DRW_Circle();
                        circle->basePoint.x = circleItem->rect().center().x();
                        circle->basePoint.y = circleItem->rect().center().y();
                        circle->basePoint.z = z; // Assuming z-coordinate is not provided
                        double radius = circleItem->rect().width() / 2.0;
                        circle->radious = radius;
                        circle->color = colorIndex;
                        circle->layer = layerName;
                        if(isRXValid && isRYValid){
                            DRW_Variant vrx(USERINFO_RX, (double)rx);
                            DRW_Variant vry(USERINFO_RY, (double)ry);
                            circle->extData.push_back(std::make_shared<DRW_Variant>(vrx));
                            circle->extData.push_back(std::make_shared<DRW_Variant>(vry));
                            qDebug() << "save cirlce22 vrx vry";
                        }
                        fData->mBlock->ent.push_back(circle);
                    }
                }
                break;
                case GraphicsLineItem::Type:
                {
                    auto lineItem = dynamic_cast<GraphicsLineItem*>(item);
                    if (lineItem) {
                        auto line = new DRW_Line();
                        line->basePoint.x = lineItem->line().x1();
                        line->basePoint.y = yScale*lineItem->line().y1();
                        line->secPoint.x = lineItem->line().x2();
                        line->secPoint.y = yScale*lineItem->line().y2();
                        line->color = colorIndex;
                        line->layer = layerName;
                        fData->mBlock->ent.push_back(line);
                    }
                }
                break;
                default:
                    break;
                }
            }
        }

        if(fData->mBlock->ent.size() > 0)
        {
            for(auto & d : fData->mBlock->ent){

                auto sizeExt = d->extData.size();
                if(sizeExt > 0){
                    qDebug() << "extend data size is " << sizeExt;
                }

                //qDebug() << "qty is " <<  fData->mBlock->ent.size() ;
            }
            auto dxfWriter = new dx_iface();
            dxfWriter->fileExport(fileName, v, binary, fData, false);
            delete dxfWriter;
            delete fData;
            qDebug() << "qty save end" ;
        }
        //bug need delete
        //delete fData;

        return isOK;
    } catch (std::exception &e) {
        delete fData;
        return e.what();
    }
}

bool CanvasView::isInvY(){
    return isInvAxisY;
}

void CanvasView::removeItem(QAbstractGraphicsShapeItem * item)
{
    scene()->removeItem(item);
}


CadFile::COLORREF CanvasView::getColorByIndex(int index)
{
    return cadFile.getColorByIndex(index);
}

int CanvasView::updateDotItem(QList<DotData> dotDatas)
{
    UnsortedItem.clear();
    QList<QGraphicsItem*> itemsToRemove;
    for (auto item : items()) {
        if (AUX_OUTER == item->data(USERINFO_AUX).toString().toInt()) {
            continue;
        } else {
            itemsToRemove.append(item);
        }
    }

    for (auto item : itemsToRemove) {
        scene()->removeItem(item);
        delete item;
    }

    double scaleY = isInvY()? -1.0 : 1.0;
    QPen ptpen;
    //用户定义，强制默认为黄色
    ptpen.setColor(QColor(255,255,32));
    ptpen.setWidth(1.1);
    ptpen.setCosmetic(true);

    int itemIndex = 0;
    for(auto & d : dotDatas) {
        double x = d.x;
        double y = scaleY*d.y;
        //  double z = d.z;
        double Radius = d.radius;
        auto item = new GraphicsDotItem(x,y,Radius);
        item->setData(USERINFO_UID, QString::number(itemIndex));
        item->setData(USERINFO_ISVALID, QString::number(1));
        item->setData(USERINFO_SHAPE, QString(typeid(GraphicsDotItem).name()));
        item->setData(USERINFO_LAYER_NAME, d.layer);
        item->setData(USERINFO_COLOR_NAME, QString::number(d.idxOfClolor));
        item->setData(USERINFO_POINTX, QString::number(d.x));
        item->setData(USERINFO_POINTY, QString::number(d.y));
        item->setData(USERINFO_POINTZ, QString::number(d.z));

        item->setData(USERINFO_RX, QString::number(d.b));
        item->setData(USERINFO_RY, QString::number(d.c));

        item->setPen(ptpen);
        item->setBrush(QBrush(QColor(255,255,32)));

        scene()->addItem(item);
        // item->show(); // a strange bug, if not show, will show before those removed, and wont show the add item
        UnsortedItem.push_back(item);

        item->stackBefore(scene()->items().first());
        item->popMenu = [=](int phase, UserItemInfo uii){
            uii.index = itemIndex;
            uii.shapeName = typeid(GraphicsDotItem).name();
            uii.source = 0x1;
            emit itemActivated(phase, uii);
        };
        itemIndex++;
    }
    scene()->update();
    return items().size();
}

//-1 bootom 1 top 0 nothing
void CanvasView::addItem(QAbstractGraphicsShapeItem *item, int TopOrBottom){
    scene()->addItem(item);
    if(TopOrBottom < 0)
    {
        item->stackBefore(scene()->items().last());
    }
    else if(TopOrBottom > 0)
    {
        item->stackBefore(scene()->items().first());
    }
}

void CanvasView::drawItem(int type)
{
    switch(type)
    {
    case ITEM_SHAPE_RECTANGLE:
        break;
    }
}
