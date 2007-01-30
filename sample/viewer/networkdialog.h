#ifndef _NETWORKDIALOG_H
#define _NETWORKDIALOG_H
#include <QDialog>
#include "ui_networkdialog.h"

class NetworkDialog : public QDialog, public Ui::NetworkDialog
{
    Q_OBJECT

public:
    NetworkDialog(QWidget *parent = 0)
        : QDialog(parent)
    { setupUi(this); }
};

#endif // _NETWORKDIALOG_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:


