#ifndef FORMINSPECTLAYOUT_H
#define FORMINSPECTLAYOUT_H

#include <QWidget>
#include <QGridLayout>

namespace Ui {
class FormInspectLayout;
}

class FormInspectLayout : public QWidget
{
    Q_OBJECT

public:
    explicit FormInspectLayout(QWidget *parent = nullptr);
    ~FormInspectLayout();

private:

    QGridLayout * layout = nullptr;
    Ui::FormInspectLayout *ui;
};

#endif // FORMINSPECTLAYOUT_H
