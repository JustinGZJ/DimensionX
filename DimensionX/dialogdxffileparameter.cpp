#include "dialogdxffileparameter.h"
#include "ui_dialogdxffileparameter.h"
#include "jsonConfig.h"
#include "machine.h"

DialogDxfFileParameter::DialogDxfFileParameter(int _idx,QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::DialogDxfFileParameter)
{
    ui->setupUi(this);
    idx = _idx;

    ui->comboBox->addItem(tr("左上角 topleft"));
    ui->comboBox->addItem(tr("右上角 topright"));
    ui->comboBox->addItem(tr("左下角 bottomleft"));
    ui->comboBox->addItem(tr("右下角 bottomright"));

    for(int i = 0;i < ui->comboBox->count();i++) {
        if(i==GetPrjI(KEY_ALIGN_CORNER(idx))){
            ui->comboBox->setCurrentIndex(i);
        }
    }
    connect(ui->comboBox, &QComboBox::currentIndexChanged,[=](){
        SetPrjS(KEY_ALIGN_CORNER(idx), QString::number(ui->comboBox->currentIndex()));
        SAVE_ALL_CONFIG();
        if(nullptr != cb_updatePath){
            cb_updatePath(idx);
        }
    });


    ui->comboBox_Start->addItem(tr("左上角开始 from topleft"));
    ui->comboBox_Start->addItem(tr("右上角开始 from topright"));
    ui->comboBox_Start->addItem(tr("左下角开始 from bottomleft"));
    ui->comboBox_Start->addItem(tr("右下角开始 from bottomright"));
    for(int i = 0;i < ui->comboBox_Start->count();i++) {
        if(i==GetPrjI(KEY_STARTFROM(idx))){
            ui->comboBox_Start->setCurrentIndex(i);
        }
    }
    connect(ui->comboBox_Start, &QComboBox::currentIndexChanged,[=](){
        //qDebug() << "select is " << ui->comboBox_Start->currentIndex();
        SetPrjS(KEY_STARTFROM(idx), QString::number(ui->comboBox_Start->currentIndex()));
        SAVE_ALL_CONFIG();
        if(nullptr != cb_updatePath){
            cb_updatePath(idx);
        }
    });

    QString content = tr("补偿X OffsetX:") + GetSettingS(KEY_ALIGN_AXIS_X(idx));
    ui->label_OffsetX->setText(content);
    content = tr("补偿Y OffsetY:") + GetSettingS(KEY_ALIGN_AXIS_Y(idx));
    ui->label_OffsetY->setText(content);

    setWindowTitle(tr("设置通道 set channel ") + QString::number(1+idx));
    connect(&timer, &QTimer::timeout, [=](){

        QString data = tr("当前X CurrentX:") + QString::number(Machine::Ins()->CurrentX.at(idx));
        ui->label_X->setText(data);
        data = tr("当前Y CurrentY:") + QString::number(Machine::Ins()->CurrentY.at(idx));
        ui->label_Y->setText(data);

        data = tr("目标X Dest X:") + QString::number(Machine::Ins()->PLCBuffDestX.at(idx));
        ui->label_DX->setText(data);
        data = tr("目标Y Dest Y:") + QString::number(Machine::Ins()->PLCBuffDestY.at(idx));
        ui->label_DY->setText(data);
        data = tr("Idx:") + QString::number(Machine::Ins()->CurrentCheckIndex.at(idx)) + \
               tr(" From PLC:") + QString::number(Machine::Ins()->PLCTirggerIndex[idx]) +\
               tr(" Send PLC:") + QString::number(Machine::Ins()->PLCToCheck[idx]) +\
               tr(" In Check") + QString::number(Machine::Ins()->PLCRunning[idx]) +\
        tr(" Over:") + QString::number(Machine::Ins()->isOver[idx]);
        ui->label_Result->setText(data);

        // 实时刷新补偿X和补偿Y的显示（配方切换时会自动更新）
        refreshOffsetDisplay();

    });
    timer.setInterval(20);
    timer.start();
}

DialogDxfFileParameter::~DialogDxfFileParameter()
{
    timer.stop();
    delete ui;
}

/**
 * @brief 刷新补偿X和补偿Y的显示
 * 
 * 该方法从配置中读取最新的补偿值并更新UI显示
 * 用于配方切换时自动更新补偿值，确保显示与当前配方一致
 */
void DialogDxfFileParameter::refreshOffsetDisplay()
{
    QString content = tr("补偿X OffsetX:") + GetSettingS(KEY_ALIGN_AXIS_X(idx));
    ui->label_OffsetX->setText(content);
    content = tr("补偿Y OffsetY:") + GetSettingS(KEY_ALIGN_AXIS_Y(idx));
    ui->label_OffsetY->setText(content);
}

void DialogDxfFileParameter::on_pushButton_SaveOffset_clicked()
{
        auto CurX = Machine::Ins()->CurrentX.at(idx);
        auto CurY = Machine::Ins()->CurrentY.at(idx);
        SetSettingS(KEY_ALIGN_AXIS_X(idx), QString::number(CurX));
        SetSettingS(KEY_ALIGN_AXIS_Y(idx), QString::number(CurY));
        MSerials::SaveSettingData();
        
        // 保存后立即刷新显示
        refreshOffsetDisplay();
        
        SAVE_ALL_CONFIG();
        if(nullptr != cb_updatePath){
            cb_updatePath(idx);
        }

}


// void DialogDxfFileParameter::on_pushButton_loadDxf_clicked()
// {
//     if(nullptr != cb_loadDxfFile){
//       QString fileName = QFileDialog::getOpenFileName(nullptr, tr("Load File"), "", tr("DXF Files (*.dxf *dwg *cwg)"));
//     //    QString fileName = QFileDialog::getOpenFileName(nullptr, tr("Load File"), "", tr("Images (*.png *.jpg *.bmp)"));
//         cb_loadDxfFile(fileName, idx) ;
//        // [[maybe_unused]] bool res = readFile(fileName.toStdString(),idx);
//     }
//     //QString fileName = QFileDialog::getOpenFileName(nullptr, tr("Load File"), "", tr("Images (*.png *.jpg *.bmp)"));
//   //  [[maybe_unused]] bool res = formDxfFile->readFile(fileName.toStdString(),formDxfFile->getCurrentViewIdx());
// }

