#include "pch.h"
#include <atomic>
#include "formdxffilectrlpannel.h"
#include "ui_formdxffilectrlpannel.h"

#if 0
QStringList DxfCtrlProjectNames;
QString DxfCtrlProjectName;
std::atomic<int>  isDxfCtrl = 0;
#endif

bool isEnableCheck = true;
FormDxfFileCtrlPannel::FormDxfFileCtrlPannel(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::FormDxfFileCtrlPannel)
{
    ui->setupUi(this);
    ui->comboBox_ProjectSel->clear();

    auto names = MSerials::Tools::DirNames("./Conf");
    QStringList Names;
    for(auto & n : names){
        Names << n;
    }
    UpdateProjectSelection(Names, GetPrjS(CONFIG_PRJ_NAME));

#if 0
    timer.setInterval(100);
    connect(&timer,&QTimer::timeout,[=](){
        if(isDxfCtrl)  {
            isDxfCtrl = false;
            isUpdateComboxPrjIng = true;

            ui->comboBox_ProjectSel->clear();
            for(auto & n: DxfCtrlProjectNames){
                ui->comboBox_ProjectSel->addItem(n);
            }
            for (int i = 0; i < ui->comboBox_ProjectSel->count(); ++i) {
                if (ui->comboBox_ProjectSel->itemText(i) == DxfCtrlProjectName) {
                    ui->comboBox_ProjectSel->setCurrentIndex(i);
                    emit changeProject(DxfCtrlProjectName);
                    break;
                }
            }

            isUpdateComboxPrjIng = false;
        }
    });
    timer.start();
#endif

    connect(ui->comboBox_ProjectSel, &QComboBox::currentTextChanged,[=](QString name){
        if(isUpdateComboxPrjIng){
            return;
        }
        emit changeProject(name);
    });


    // if(isEnableCheck){
    //     ui->pushButton_EnableCheck->setStyleSheet("background-color: #65FE99");
    // }
    // else{
    //     ui->pushButton_EnableCheck->setStyleSheet("background-color: #FE6599");
    // }

    formCCT = new FormCCT(ui->scrollArea);
}

FormDxfFileCtrlPannel::~FormDxfFileCtrlPannel()
{
    delete ui;
}

QComboBox * FormDxfFileCtrlPannel::getProjectComboBox()
{
    return ui->comboBox_ProjectSel;
}


void FormDxfFileCtrlPannel::UpdateProjectWithName(QString name)
{
    for (int i = 0; i < ui->comboBox_ProjectSel->count(); ++i) {
        if (ui->comboBox_ProjectSel->itemText(i) == name) {
            ui->comboBox_ProjectSel->setCurrentIndex(i);
           // emit changeProject(name);
            return;
        }
    }
}

void FormDxfFileCtrlPannel::UpdateProjectSelection(QStringList names, QString name)
{
    //isDxfCtrl = true;
    auto & DxfCtrlProjectNames = names;
    auto & DxfCtrlProjectName = name;
    isUpdateComboxPrjIng = true;
    ui->comboBox_ProjectSel->clear();
    for(auto & n: DxfCtrlProjectNames){
        ui->comboBox_ProjectSel->addItem(n);
    }
    for (int i = 0; i < ui->comboBox_ProjectSel->count(); ++i) {
        if (ui->comboBox_ProjectSel->itemText(i) == DxfCtrlProjectName) {
            ui->comboBox_ProjectSel->setCurrentIndex(i);
            emit changeProject(DxfCtrlProjectName);
            break;
        }
    }

    isUpdateComboxPrjIng = false;
}

void FormDxfFileCtrlPannel::setEditText(QString str){
    ui->pushButton_EditParameter->setText(str);
}

// void FormDxfFileCtrlPannel::on_pushButton_load_clicked()
// {
//     emit pushButton_load();
// }


void FormDxfFileCtrlPannel::on_pushButton_EditParameter_clicked()
{
    emit pushButton_EditPara();
}


// void FormDxfFileCtrlPannel::on_pushButton_Sort_clicked()
// {
//     emit sort(0,0);
// }


// void FormDxfFileCtrlPannel::on_pushButton_EnableCheck_clicked()
// {

//     isEnableCheck = !isEnableCheck;
//     if(isEnableCheck){
//         ui->pushButton_EnableCheck->setStyleSheet("background-color: #65FE99");
//     }
//     else{
//         ui->pushButton_EnableCheck->setStyleSheet("background-color: #FE6599");
//     }
// }


void FormDxfFileCtrlPannel::on_pushButton_SaveCCT_clicked()
{
    emit pushButton_SaveCCT();
}

