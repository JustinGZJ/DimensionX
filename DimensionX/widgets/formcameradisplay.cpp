#include "formcameradisplay.h"
#include "ui_formcameradisplay.h"
#include "hallabel.h"

FormCameraDisplay::FormCameraDisplay(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::FormCameraDisplay)
{
    ui->setupUi(this);
    static HalconCpp::HTuple m_hHalconID;
    HalconCpp::SetCheck("~father");
    HalconCpp::OpenWindow(0,0, width(), height(), (long long)this->winId(), "visible", "black", &m_hHalconID);
    HalconCpp::SetCheck("father");
}


FormCameraDisplay::~FormCameraDisplay()
{
    delete ui;
}
