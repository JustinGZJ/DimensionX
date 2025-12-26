#ifndef FORMINSPECTEDITAREA_H
#define FORMINSPECTEDITAREA_H

#include <QWidget>

namespace Ui {
class FormInspectEditArea;
}

class FormInspectEditArea : public QWidget
{
    Q_OBJECT

public:
    explicit FormInspectEditArea(QWidget *parent = nullptr);
    ~FormInspectEditArea();

private:
    Ui::FormInspectEditArea *ui;
};

#endif // FORMINSPECTEDITAREA_H
