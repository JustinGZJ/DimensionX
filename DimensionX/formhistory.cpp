#include "pch.h"
#include "formhistory.h"
#include "ui_formhistory.h"

FormHistory::FormHistory(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::FormHistory)
{
    ui->setupUi(this);
    gridLayout = new QGridLayout(this);
    textBrower = std::make_unique<QTextBrowser>();
    gridLayout->addWidget(textBrower.get(),0,0,1,1);
    timer.setInterval(33);
    connect(&timer, &QTimer::timeout,[=](){
        showHistory();
    });
    timer.start();
}



FormHistory::~FormHistory()
{
    timer.stop();
    delete ui;
}


void FormHistory::addInfo(QString Error){
    QString timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss.zzz");
    QString entry = "["+timestamp + "] " + Error;
    std::lock_guard<std::mutex> lock(mtx);
    HistoryError << entry;
}

void FormHistory::showHistory()
{
    std::lock_guard<std::mutex> lock(mtx);
    static auto PreLen = 0;
    auto Len = HistoryError.length();
    if(Len != PreLen)
    {
        while(HistoryError.length() > HistoryLength){
           HistoryError.pop_front();
        }
        Len = PreLen = HistoryError.length();

        QString Str;
        for(auto &s : HistoryError){
            Str += (s+"\n");
        }
        textBrower->setText(Str);

        if (!Str.isEmpty())
        {
            Str.chop(1);
        }

        QTextCursor cursor = textBrower->textCursor();
        cursor.movePosition(QTextCursor::End);
        textBrower->setTextCursor(cursor);
    }
}
