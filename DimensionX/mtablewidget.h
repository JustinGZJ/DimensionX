#ifndef MTABLEWIDGET_H
#define MTABLEWIDGET_H

#include <qapplication.h>
#include <qmimedata.h>
#include <qdrag.h>
#include <QTableWidget>
#include <QMouseEvent>
#include <QPoint>

class MTableWidget : public QTableWidget
{
    Q_OBJECT
public:
    explicit MTableWidget(QWidget *parent = 0)
        :QTableWidget(parent){
        setAcceptDrops(true);
    }

    explicit MTableWidget(int rows, int columns, QWidget *parent = nullptr)
        :QTableWidget(rows, columns, parent){
        setAcceptDrops(true);
    }
    ~MTableWidget(){}
private:

    QPoint startPos;
    static int ManHattanDistance(QPoint a, QPoint b){
        return abs(a.x() - b.x()) + abs(a.y() - b.y());
    }

    void performDrag(){
        QTableWidgetItem *item = currentItem();
        if (item) {
            QMimeData *mimeData = new QMimeData;
            mimeData->setText(item->text());
            QDrag *drag = new QDrag(this);
            drag->setMimeData(mimeData);
            drag->setPixmap(QPixmap(":/images/person.png"));
            if (drag->exec(Qt::MoveAction) == Qt::MoveAction)
                delete item;
        }
    }

protected:
    void mousePressEvent(QMouseEvent *event){
        if (event->button() == Qt::LeftButton)
            startPos = event->pos();
        else if(event->button() == Qt::RightButton){
        }
        QTableWidget::mousePressEvent(event);
    }

    void mouseMoveEvent(QMouseEvent * event){
        if (event->buttons() & Qt::LeftButton) {
            int distance = ManHattanDistance(event->pos(), startPos);
            if (distance >= QApplication::startDragDistance())
                performDrag();
        }
        QTableWidget::mouseMoveEvent(event);
    }

    //有文件拖动到窗口上时，触发此dragEnterEvent事件
    void dragEnterEvent(QDragEnterEvent *event){
        //当为同一个应用程序的一部分时，event->source()返回启动这个拖动窗口部件的指针
        MTableWidget *source =
            qobject_cast<MTableWidget *>(event->source());
        if (source && source != this) {
            //确认是一个移动的操作
            event->setDropAction(Qt::MoveAction);
            event->accept();
        }
    }


    void dragMoveEvent(QDragMoveEvent *event){
        MTableWidget *source =
            qobject_cast<MTableWidget  *>(event->source());
        if (source && source != this) {
            event->setDropAction(Qt::MoveAction);
            event->accept();
        }
    }

    void dropEvent(QDropEvent *event){
        MTableWidget  *source =
            qobject_cast<MTableWidget  *>(event->source());
        if (source && source != this) {
            event->setDropAction(Qt::MoveAction);
            event->accept();
        }
    }

};


#endif // MTABLEWIDGET_H
