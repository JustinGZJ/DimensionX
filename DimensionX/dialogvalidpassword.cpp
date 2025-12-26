#include "pch.h"
#include "dialogvalidpassword.h"
#include "ui_dialogvalidpassword.h"

DialogValidPassWord::DialogValidPassWord(QString * _PassWord ,QWidget *parent) :
    QDialog(parent),
    ui(new Ui::DialogValidPassWord)
{
    ui->setupUi(this);
    ui->retranslateUi(this);
    //result = PASSWORD_VALID_NG;
    PassWord = _PassWord;
    ui->lineEdit_PassWord->setText("input 6 digits");
}

DialogValidPassWord::~DialogValidPassWord()
{
    delete ui;
}

void DialogValidPassWord::on_pushButton_Comfirm_clicked()
{
    auto Pwd = ui->lineEdit_PassWord->text();
    if(nullptr != PassWord){
        *PassWord = Pwd;
    }
    close();
}

void DialogValidPassWord::on_pushButton_Cancel_clicked()
{
    if(nullptr != PassWord){
        PassWord->clear();
    }
    close();
}
