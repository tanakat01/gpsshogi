#ifndef _KISENDIALOG_H
#define _KISENDIALOG_H
#include <QDialog>
#include "ui_kisendialog.h"

class KisenDialog : public QDialog, public Ui::KisenDialog
{
    Q_OBJECT

public:
    KisenDialog(QWidget *parent = 0)
        : QDialog(parent)
    { setupUi(this); }
};

#endif // _KISENDIALOG_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:

