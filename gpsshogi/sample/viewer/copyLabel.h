#ifndef _COPY_LABEL_H
#define _COPY_LABEL_H
#include <qlabel.h>

class QContextMenuEvent;

class CopyLabel : public QLabel
{
Q_OBJECT
public:
  CopyLabel(const QString &text, QWidget *parent, const char *name = 0)
    : QLabel(text, parent, name) {
  }
  void contextMenuEvent(QContextMenuEvent *);
private slots:
  void copy();
};

#endif // _COPY_LABEL_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
