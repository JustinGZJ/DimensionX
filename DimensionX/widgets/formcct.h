#ifndef FORMCCT_H
#define FORMCCT_H

#include <QWidget>
#include "./formcct.h"
#include "./mtablewidget.h"

namespace Ui {
class FormCCT;
}


struct LayerInfo{
    QString LayerName;
    int CCT = 0;
    int Sigma = 0;
};

class FormCCT : public QWidget
{
    Q_OBJECT

public:
    explicit FormCCT(QWidget *parent = nullptr);
    ~FormCCT();

    //更新层名，更新色温，更新误差
    void UpdateTable(std::vector<LayerInfo> Infos, int _mapIdx);

signals:
    void changeParameter(std::vector<LayerInfo>, int);


private slots:
    void onCellChanged(int row, int column);


private:
    int mapIdx = 0;
    Ui::FormCCT *ui;
    std::vector<LayerInfo> mInfos;
    MTableWidget *mCCTTable = nullptr;
};

#endif // FORMCCT_H
