#ifndef FORMLAYERSELECTION_H
#define FORMLAYERSELECTION_H

#include <QWidget>

namespace Ui {
class FormLayerSelection;
}

class FormLayerSelection : public QWidget
{
    Q_OBJECT

public:
    explicit FormLayerSelection(QWidget *parent = nullptr);
    ~FormLayerSelection();

private:
    Ui::FormLayerSelection *ui;
};

#endif // FORMLAYERSELECTION_H
