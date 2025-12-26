#include "formmotionpannel.h"
#include "ui_formmotionpannel.h"
#include <QStringList>

FormMotionPannel::FormMotionPannel(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::FormMotionPannel)
{
    ui->setupUi(this);

    QStringList SpeedList;
    SpeedList << "1" << "5" << "10" << "20" << "30" << "50" << "75" << "100";
    ui->comboBox->addItems(SpeedList);
}

FormMotionPannel::~FormMotionPannel()
{
    delete ui;
}
