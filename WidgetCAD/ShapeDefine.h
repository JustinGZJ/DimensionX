#ifndef SHAPEDEFINE_H
#define SHAPEDEFINE_H

#include <QGraphicsItem>

enum ALIGN_CORNER{
    TOP_LEFT,
    TOP_RIGHT,
    BOTTOM_LEFT,
    BOTTOM_RIGHT
};

enum SORT_METHOD{
    SORT_BY_DEFAULT = 0,
    SORT_BY_HORIZENTAL,
    SORT_BY_VERTICAL,
    SORT_BY_FAST
};


enum ITEM_SHAPE_TYPE{
    ITEM_SHAPE_LINE = 110,
    ITEM_SHAPE_RECTANGLE = 111,
    ITEM_SHAPE_CIRCLE = 112,
    ITEM_SHAPE_DOT = 113,
    ITEM_SHAPE_POLYGAN = 114
};


#define USERINFO_UID (QGraphicsItem::UserType+0)
#define USERINFO_INDEX (QGraphicsItem::UserType+1)
#define USERINFO_REDIRECTIDX (QGraphicsItem::UserType+2)
#define USERINFO_SHAPE (QGraphicsItem::UserType+3)
#define USERINFO_ROWS (QGraphicsItem::UserType+4)
#define USERINFO_COLS (QGraphicsItem::UserType+5)
#define USERINFO_POINTX (QGraphicsItem::UserType+101)
#define USERINFO_POINTY (QGraphicsItem::UserType+102)
#define USERINFO_POINTZ (QGraphicsItem::UserType+103)
#define USERINFO_POINTA (QGraphicsItem::UserType+104)
#define USERINFO_POINTB (QGraphicsItem::UserType+105)
#define USERINFO_POINTC (QGraphicsItem::UserType+106)
#define USERINFO_POINTXOFFSET (QGraphicsItem::UserType+107)
#define USERINFO_POINTYOFFSET (QGraphicsItem::UserType+108)
#define USERINFO_POINTZOFFSET (QGraphicsItem::UserType+109)
#define USERINFO_MAPIDX (QGraphicsItem::UserType+999)
#define USERINFO_AUX (QGraphicsItem::UserType+1000)
//cha bu
#define USERINFO_IMPUTATION (QGraphicsItem::UserType+1001)
#define USERINFO_ERRORINFO (QGraphicsItem::UserType+1002)
#define USERINFO_TIMESTAMPSNAP (QGraphicsItem::UserType+1003)
#define USERINFO_TIMESTAMPEVT (QGraphicsItem::UserType+1004)
//角度
#define USERINFO_RX (QGraphicsItem::UserType+1100)
#define USERINFO_RY (QGraphicsItem::UserType+1101)

//item can be saved in dxf, if 1
#define USERINFO_ISVALID (QGraphicsItem::UserType+2000)
// //by layer is -1
// #define USERINFO_SEG_BY_IDX (QGraphicsItem::UserType+2001)
// //by layer is -1
// #define USERINFO_COLOR_BY_IDX (QGraphicsItem::UserType+2002)

#define USERINFO_LAYER_NAME (QGraphicsItem::UserType+2003)

#define USERINFO_COLOR_NAME (QGraphicsItem::UserType+2004)

#define USERINFO_CCT (QGraphicsItem::UserType+3000)
#define USERINFO_CCT_OFFSET (QGraphicsItem::UserType+3001)

struct _DotMap{
    _DotMap(QAbstractGraphicsShapeItem *_item, double _x, double _y, int _idx, int _uid){
        item = _item;
        x = _x;
        y = _y;
        index = _idx;
        uid = _uid;
    }
    QAbstractGraphicsShapeItem* item;
    double x = 0;
    double y = 0;
    int index = 0;
    int uid = 0;
    //辅助排序用的
    int aux = 0;
};

struct UserItemInfo{
public:
    //没有排列的序号
    int index = 0;
    //排列后的序号
    int redirectIndex = 0;
    //图元唯一标识符
    int uid = 0;

    //触发源, 0x1 is leftutton
    int source = 0x1;
    //图元名称
    std::string shapeName = "";
};



#endif // SHAPEDEFINE_H
