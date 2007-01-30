#ifndef _QUIESCENCESEARCHDIALOG_H
#define _QUIESCENCESEARCHDIALOG_H
#include "ui_quiescencesearchdialog.h"

class QuiescenceSearchDialog : public QDialog, public Ui::QuiescenceSearchDialog
{
    Q_OBJECT

public:
    QuiescenceSearchDialog(QWidget *parent = 0)
        : QDialog(parent)
    { setupUi(this); }
};

#endif // _QUIESCENCESEARCHDIALOG_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
