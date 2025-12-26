#include "formlayerselection.h"
#include "ui_formlayerselection.h"

FormLayerSelection::FormLayerSelection(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::FormLayerSelection)
{
    ui->setupUi(this);
}

FormLayerSelection::~FormLayerSelection()
{
    delete ui;
}
