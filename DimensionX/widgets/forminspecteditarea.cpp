#include "pch.h"
#include "Style.h"
#include "forminspecteditarea.h"
#include "../../WidgetCAD/widgetcad.h"
#include "ui_forminspecteditarea.h"

FormInspectEditArea::FormInspectEditArea(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::FormInspectEditArea)
{
    ui->setupUi(this);

    auto & BtW = Style::Ins()->StyleButtonWidth;
    auto & BtH = Style::Ins()->StyleButtonHeight;
    //ui->tabWidget->setTabPosition(QTabWidget::TabPosition::South);
    auto hLayout = new QVBoxLayout(this);


    auto toolBar = new QToolBar();
    toolBar->setFixedHeight(BtH);
    {
        QPushButton * button = new QPushButton("dot");
        button->setFixedSize(QSize(BtW,BtH));
        toolBar->addWidget(button);
    }

    auto tab = new QTabWidget();
    tab->insertTab(0,new CanvasView(), "display");



    hLayout->addWidget(toolBar);
    hLayout->addWidget(tab);

    setLayout(hLayout);


}

FormInspectEditArea::~FormInspectEditArea()
{
    delete ui;
}
