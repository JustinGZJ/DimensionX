#ifndef CANVASVIEW_H
#define CANVASVIEW_H
#include <QGraphicsView>
#include <QOpenGLWidget>
#include <QObject>
#include "WidgetCAD_global.h"
#include "cadfile.h"
#include "ShapeDefine.h"

//allow file
class QWheelEvent;
class QKeyEvent;

class WIDGETCAD_EXPORT CanvasView : public QGraphicsView
{
    Q_OBJECT
public:
    enum INTERACTION
    {
        ACT_NONE = 0,
        ACT_DRAW_RECT_START,
        ACT_DRAW_RECT,
        ACT_DRAW_PYLON_START,
        ACT_DRAW_PYLON,
        ACT_MOVING
    };

    //only for cnc use, for user
    struct DotData{
        double x = 0;
        double y = 0;
        double z = 0;
        double a = 0;
        double b = 0;
        double c = 0;
        double accA = 0;
        double accB = 0;
        double accC = 0;
        double radius = 10.0;
        int idxOfClolor = -1;
        QString layer = "";
    };

public:
    explicit CanvasView(QWidget *parent = nullptr,bool enableOpenGL = false);
    int CurrentDotIndex = -1;
    void setLeftButtonAction(INTERACTION act){InterAction = act;}
    //each canvas should have uid
    void setUID(int uid);
    int UID();   //every canvas has it's ID

    void fitInViewEx(QRectF fit,bool isUpdateFitView = false, Qt::AspectRatioMode mode = Qt::KeepAspectRatio);
    QRectF getFitView() const;

    //item relation, draw item
    void drawItem(int);
    //blow are some fuctions for user
    bool loadFile(std::string fileName = "./A.dxf");
    std::string saveFile(std::string fileName = "./A.dxf");
    void addItem(QAbstractGraphicsShapeItem * item, int TopOrBottom = 0);
    void removeItem(QAbstractGraphicsShapeItem * item);

    //special invert the coordinate
    bool isInvY();    //display coordinate is invert
    CadFile::COLORREF getColorByIndex(int index);

    int updateDotItem(QList<DotData> dotDatas);

signals:
    //let it know this canvas has been activated, it will call a uid
    void activated(int);
    void itemActivated(int phase, UserItemInfo userInfo);

protected:
    void keyPressEvent(QKeyEvent *event) Q_DECL_OVERRIDE;
    void mouseMoveEvent(QMouseEvent *event) Q_DECL_OVERRIDE;
    void mousePressEvent(QMouseEvent *event) Q_DECL_OVERRIDE;
    void mouseReleaseEvent(QMouseEvent *event) Q_DECL_OVERRIDE;
    void wheelEvent(QWheelEvent *event) Q_DECL_OVERRIDE;
    void paintEvent(QPaintEvent *event);

public Q_SLOTS:
    void zoom(float scaleFactor);
    void zoomIn();
    void zoomOut();
    void translate(QPointF delta);

public:
    //will sort circle item, and get index from here
    std::vector<QAbstractGraphicsShapeItem*> SortedItem, UnsortedItem, ReversedItem;
    //for user's project editing
    void showCadElement(float UserRadius = 10);
    //display the path of device will run
    void showAlgrothimPath();

    // Custom data
    QVariant data(int key) const;
    void setData(int key, const QVariant &value);

    //OuterLine  up down left right
    std::vector<QLineF> OutterLines;
    //suggestion get the corner by getFitView
    std::vector<QPointF> CornerPoints;
    double MaxX = 0.0, MinX = 0.0, MaxY = 0.0, MinY = 0.0, MaxZ = 0.0, MinZ = 0.0;

private:
    QGraphicsItem * CurrentItem = nullptr;
    Qt::MouseButton m_translateButton;
    qreal m_translateSpeed;
    qreal m_zoomDelta;
    bool m_bMouseTranslate;
    QPoint m_lastMousePos;
    qreal m_scale;
    qreal XOffset;
    qreal YOffset;
    QImage qImage;
    QPixmap pixmap;
    QStringList ImageFileType;
    //about drawing item ont the view
    QPointF startPoint;
    bool drawing = false;

    QOpenGLWidget *glWidget = nullptr;
    std::vector<QLineF> find2VerticalAnd2Horizental(std::vector<QLineF> & lines);

    bool isInvAxisY = true;
    QRectF FitedView;
    INTERACTION InterAction;
    CadFile cadFile;
    int _uid;
    //temp store lines
    std::vector<QLineF> lineSegments;

    QMap<int, QVariant> _data;
};


#endif // CANVASVIEW_H
