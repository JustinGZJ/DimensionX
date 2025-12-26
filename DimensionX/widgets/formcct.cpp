#include "./pch.h"
#include "formcct.h"
#include "ui_formcct.h"

FormCCT::FormCCT(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::FormCCT)
{
    ui->setupUi(this);

    QStringList OriginTitle;
    OriginTitle.clear();
    mCCTTable = new MTableWidget();
    ui->gridLayout->addWidget(mCCTTable);
    mCCTTable->setColumnCount(3);
    OriginTitle << tr("layer") << tr("cct") << tr("+/-");
    mCCTTable ->setHorizontalHeaderLabels(OriginTitle);
    mCCTTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    connect(mCCTTable, &QTableWidget::cellChanged, this, &FormCCT::onCellChanged);
}

void FormCCT::UpdateTable(std::vector<LayerInfo> Infos, int _mapIdx){
    mapIdx = _mapIdx;
    mInfos = Infos;
    mCCTTable->clear();
    mCCTTable->setRowCount(static_cast<int>(Infos.size()));
    mCCTTable->setColumnCount(3);

    QStringList headers;
    headers << tr("Layer") << tr("CCT") << tr("+/-");
    mCCTTable->setHorizontalHeaderLabels(headers);

    for (size_t i = 0; i < Infos.size(); ++i)
    {
        const LayerInfo &info = Infos[i];
        mCCTTable->setItem(static_cast<int>(i), 0, new QTableWidgetItem(info.LayerName));
        mCCTTable->item(static_cast<int>(i), 0)->setFlags(Qt::ItemIsSelectable | Qt::ItemIsEnabled); // Make first column read-only
        mCCTTable->setItem(static_cast<int>(i), 1, new QTableWidgetItem(QString::number(info.CCT)));
        mCCTTable->setItem(static_cast<int>(i), 2, new QTableWidgetItem(QString::number(info.Sigma)));
    }
}

FormCCT::~FormCCT()
{
    delete ui;
}

void FormCCT::onCellChanged(int row, int column)
{
    if (column == 1 || column == 2)
    {
        bool ok;
        if (column == 1)
        {
            mInfos[row].CCT = mCCTTable->item(row, column)->text().toInt(&ok);
        }
        else if (column == 2)
        {
            mInfos[row].Sigma = mCCTTable->item(row, column)->text().toInt(&ok);
        }

        if (ok)
        {
            emit changeParameter(mInfos, mapIdx);
        }
    }
}
