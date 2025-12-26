#ifndef MLISTWIDGET_H
#define MLISTWIDGET_H

#include <qlistwidget.h>
#include <qmimedata.h>
#include <qdrag.h>

class MListWidget : public QListWidget
{
    Q_OBJECT
public:
    MListWidget(QStringList ItemNames,QWidget *parent = 0);
    MListWidget(QWidget *parent = 0);
    ~MListWidget();

    QStringList getItems(){
        QStringList lst;
        for(int i = 0; i < this->count(); i++){
            QListWidgetItem *item = this->item(i);
            if (item) {
                lst << item->text();
            }
        }
        return lst;
    }
    void refreshItems(QStringList & Items);

    //等价于std::function<void(int)> eventInfo = nullptr;
signals:
    void eventInfo(int);

protected:
    void mousePressEvent(QMouseEvent *event);
    void mouseMoveEvent(QMouseEvent *event);
    void dragEnterEvent(QDragEnterEvent *event);
    void dragMoveEvent(QDragMoveEvent *event);
    void dropEvent(QDropEvent *event);

private:
    bool *isChanged = nullptr;
    void performDrag();
    QStringList mItemNames;
    QPoint startPos;
};
#endif
