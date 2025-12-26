#include "mlistwidget.h"
#include <QMouseEvent>
#include <iostream>
#include <QApplication>


MListWidget::MListWidget(QStringList ItemNames,QWidget *parent)
    :QListWidget(parent)
{
    setAcceptDrops(true);
    mItemNames = ItemNames;
    addItems(ItemNames);
}

MListWidget::MListWidget( QWidget *parent)
    :QListWidget(parent)
{
    setAcceptDrops(true);
}

void MListWidget::refreshItems(QStringList & Items)
{
    mItemNames = Items;
    clear();
    addItems(Items);
}

void MListWidget::mousePressEvent(QMouseEvent *event)
{
    //获取鼠标按下时候的坐标
    if (event->button() == Qt::LeftButton)
        startPos = event->pos();
    QListWidget::mousePressEvent(event);
}

MListWidget::~MListWidget()
{
}

int ManHattanDistance(QPoint a, QPoint b)
{
    return abs(a.x() - b.x()) + abs(a.y() - b.y());
}

void MListWidget::mouseMoveEvent(QMouseEvent * event)
{
    if (event->buttons() & Qt::LeftButton) {
        //int distance = (event->pos() - startPos).manhattanLngth();
        int distance = ManHattanDistance(event->pos(), startPos);
        //如果长度大于推荐的拖动起始距离，则认为是拖动(存在用户手抖的情况)
        if (distance >= QApplication::startDragDistance())
            performDrag();
    }
    QListWidget::mouseMoveEvent(event);
}
//有文件拖动到窗口上时，触发此dragEnterEvent事件
void MListWidget::dragEnterEvent(QDragEnterEvent *event)
{
    //当为同一个应用程序的一部分时，event->source()返回启动这个拖动窗口部件的指针
    MListWidget *source =
        qobject_cast<MListWidget *>(event->source());
    if (source && source != this) {
        //确认是一个移动的操作
        event->setDropAction(Qt::MoveAction);
        event->accept();
        //if (isChanged) *isChanged = true;
    }
}

void MListWidget::dragMoveEvent(QDragMoveEvent *event)
{
    MListWidget *source =
        qobject_cast<MListWidget *>(event->source());
    if (source && source != this) {
        event->setDropAction(Qt::MoveAction);
        event->accept();
        //if (isChanged) *isChanged = true;
    }
}

void MListWidget::dropEvent(QDropEvent *event)
{
    MListWidget *source =
        qobject_cast<MListWidget *>(event->source());
    if (source && source != this) {
        //得到数据并增加到列表中
        QString Str = event->mimeData()->text();
        addItem(Str);
        mItemNames.clear();
        for (int i = 0; i < this->count(); i++)
        {
            mItemNames<<this->item(i)->text();
        }
        event->setDropAction(Qt::MoveAction);
        event->accept();
        emit eventInfo(0);
    }
}

void MListWidget::performDrag()
{
    //当前被拖动的选项
    QListWidgetItem *item = currentItem();
    if (item) {
        QMimeData *mimeData = new QMimeData;
        mimeData->setText(item->text());

        QDrag *drag = new QDrag(this);
        drag->setMimeData(mimeData);
        drag->setPixmap(QPixmap(":/images/person.png"));
        //进行拖动操作
        if (drag->exec(Qt::MoveAction) == Qt::MoveAction)
        {
            delete item;
            mItemNames.clear();
            for (int i = 0; i < this->count(); i++)
            {
                mItemNames<<this->item(i)->text();
            }
            emit eventInfo(0);
        }
    }
}
