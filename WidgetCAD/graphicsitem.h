#ifndef GRAPHICSITEM_H
#define GRAPHICSITEM_H
#include "WidgetCAD_global.h"
#include <QGraphicsItem>
#include <functional>
#include "ShapeDefine.h"

class GraphicsRectItemPrivate;
class WIDGETCAD_EXPORT GraphicsRectItem : public QAbstractGraphicsShapeItem
{
public:
    explicit GraphicsRectItem(QGraphicsItem *parent = nullptr);
    explicit GraphicsRectItem(const QRectF &rect, QGraphicsItem *parent = nullptr);
    explicit GraphicsRectItem(qreal x, qreal y, qreal w, qreal h, QGraphicsItem *parent = nullptr);
    ~GraphicsRectItem();
    QRectF rect() const;
    void setRect(const QRectF &rect);
    inline void setRect(qreal x, qreal y, qreal w, qreal h);
    QRectF boundingRect() const override;
    void advance(int phase);
    QPainterPath shape() const override;
    bool contains(const QPointF &point) const override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget = nullptr) override;
    bool isObscuredBy(const QGraphicsItem *item) const override;
    QPainterPath opaqueArea() const override;
    enum { Type = ITEM_SHAPE_RECTANGLE };
    int type() const override;
    std::function<void(int, UserItemInfo)> popMenu = nullptr;
    //sth is not Valid will not save to dxf
    int ColorIndex = -1;  //bylayer
    int LineSegIndex = -1; //bylayer
    bool isValid = true;

protected:
    bool supportsExtension(Extension extension) const override;
    void setExtension(Extension extension, const QVariant &variant) override;
    QVariant extension(const QVariant &variant) const override;
private:
    //shape data
    mutable QRectF ShapeRect;
    QRectF DrawingboundRect;
    Q_DISABLE_COPY(GraphicsRectItem)
};



class WIDGETCAD_EXPORT GraphicsDotItem : public QAbstractGraphicsShapeItem
{
public:
    GraphicsDotItem();
    explicit GraphicsDotItem(qreal _x, qreal _y, double _radius, double _orgRadius = 0.0, unsigned int _uid = 0, QGraphicsItem *parent = nullptr);
    ~GraphicsDotItem(){}
public:
    bool isDot(){
        return OrgRadius < 0.00001;
    }
    QRectF rect() const;
    QRectF boundingRect() const override;
    void advance(int phase) override;
    void setPen(const QPen & pen) {QAbstractGraphicsShapeItem::setPen(pen);}
    void setBrush(const QBrush & brush){QAbstractGraphicsShapeItem::setBrush(brush);}
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget = nullptr) override;
    void mousePressEvent(QGraphicsSceneMouseEvent *event) override;
    void mouseReleaseEvent(QGraphicsSceneMouseEvent *event) override{
        setSelected(false);
        QGraphicsItem::mouseReleaseEvent(event);
    }
    enum { Type = ITEM_SHAPE_DOT };
    int type() const override;
    std::function<void(int, UserItemInfo)> popMenu = nullptr;
    int ColorIndex = -1;  //bylayer
    int LineSegIndex = -1; //bylayer
    bool isValid = true;

    double getX() {return x;}
    double getY() {return y;}
    double getRadius() {return OrgRadius;}

private:
    //shapeData, dot need x y and radius
    double x = 0,y = 0,radius = 5;
    double OrgRadius = 0.0;
    mutable QRectF ShapeRect;
    QRectF DrawingboundRect;
    Q_DISABLE_COPY(GraphicsDotItem)
};


class WIDGETCAD_EXPORT GraphicsPolygonItem : public QGraphicsPolygonItem
{
public:
    explicit GraphicsPolygonItem(QGraphicsItem *parent = nullptr);
    explicit GraphicsPolygonItem(const QPolygonF &polygon,
                                  QGraphicsItem *parent = nullptr);
    virtual ~GraphicsPolygonItem(){}


    void advance(int phase) override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget = nullptr) override;

    enum { Type = ITEM_SHAPE_POLYGAN };
    int type() const override;
    std::function<void(int, UserItemInfo)> popMenu = nullptr;
    int ColorIndex = -1;  //bylayer
    int LineSegIndex = -1; //bylayer
    bool isValid = true;

private:
    Q_DISABLE_COPY(GraphicsPolygonItem)
};

class WIDGETCAD_EXPORT GraphicsLineItem : public QGraphicsLineItem
{
public:
    explicit GraphicsLineItem(const QLineF &line, QGraphicsItem *parent = nullptr)
        :QGraphicsLineItem(line, parent)
    {
    }
    ~GraphicsLineItem(){}
    enum { Type = ITEM_SHAPE_LINE };
    int type() const override{return Type;}
    std::function<void(int, UserItemInfo)> popMenu = nullptr;
    int ColorIndex = -1;  //bylayer
    int LineSegIndex = -1; //bylayer
    bool isValid = true;
private:
    Q_DISABLE_COPY(GraphicsLineItem)
};

#endif // GRAPHICSITEM_H
