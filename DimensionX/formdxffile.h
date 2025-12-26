#ifndef FORMDXFFILE_H
#define FORMDXFFILE_H

#include <vector>
#include <QWidget>
#include <QStackedWidget>
#include <QGridLayout>
#include "wrapmat.h"
#include "formdxffilectrlpannel.h"
#include <QTimer>
#include "../WidgetCAD/widgetcad.h"
#include "./widgets/hallabel.h"



#define USE_LABEL_DISP
#define CHECK_MAPIDX(x) {if(0!=x)x=1;}


namespace Ui {
class FormDxfFile;
}

class FormDxfFile : public QWidget
{
    Q_OBJECT

public:
    explicit FormDxfFile(QWidget *parent = nullptr);
    ~FormDxfFile();
    int getCurrentViewIdx();
    void addItem(QGraphicsItem *item, int mapIdx = 0);
    bool readFile(QString fileName, int mapIdx, bool isSavePath = false , ALIGN_CORNER A_c = ALIGN_CORNER::TOP_LEFT, SORT_METHOD sort = SORT_METHOD::SORT_BY_HORIZENTAL);
    void ShowCAD(int mapIdx);
    void ShowPath(int mapIdx);
    std::tuple<int,int> SortItemRunPath(int mapIdx = 0, ALIGN_CORNER A_c = ALIGN_CORNER::TOP_LEFT, SORT_METHOD sort = SORT_METHOD::SORT_BY_HORIZENTAL);
    void FitView(int mapIdx = 0);
    void setItemResult(int Idx, int Result, int MapIdx, QString ErrorInfo);
    void setLabelResult(QString Content, QString ColorStr, int mapIdx);
    void clearItemResult(int mapIdx);
    void updatePath(int mapIdx);
    QRectF getOuter(int mapIdx = 0);
    FormDxfFileCtrlPannel *ctrlPannel = nullptr;
    CanvasView * getCanvas(int mapIdx){
        return canvasViews.at(mapIdx);
    }

    void updateMapTable(int mapIdx, bool NeedFromJson = false, bool UpdateLayerColor = true);

    void StopTimer(){
        timer.stop();
    }

    void startTimer(){
        timer.start();
    }

    size_t getLEDQty(int mapIdx){
        try {
            return canvasViews.at(mapIdx)->UnsortedItem.size();
        } catch (std::out_of_range e) {
            (void)e;
            return 0;
        }
    }

signals:
    void changeView();
    void updatePathData(std::vector<QAbstractGraphicsShapeItem*>, int);

protected:
    void resizeEvent(QResizeEvent *event);

private:
    bool isInit = true;
    int DelaySaveCnt = 20;
    QRectF outer[8];
    void DispImage(const WrapMat & Image, int mapIdx, bool isShowResult = true);
    std::vector<CanvasView*> canvasViews;
    std::vector<DeviceSence*> deviceSences;
    std::vector<QStackedWidget*> stackedWidgets;

    QLabel* Result[2];

#ifdef USE_LABEL_DISP
    QLabel *showResult = nullptr;
#else
    HALLabel * showResult = nullptr;
#endif
    std::vector<int> CurPointBak;
    QTimer timer;
    QGridLayout *layout = nullptr;
    Ui::FormDxfFile *ui;
};

#endif // FORMDXFFILE_H
