#ifndef _CLICKABLE_LABEL_H
#define _CLICKABLE_LABEL_H
#include "copyLabel.h"

class QMouseEvent;

class ClickableLabel : public CopyLabel
{
Q_OBJECT
public:
  ClickableLabel(const QString &text, QWidget *parent, const char *name = 0)
    : CopyLabel(text, parent, name) {
  }
protected:
  void mousePressEvent(QMouseEvent *event);
signals:
  void clicked();
};

#endif // _CLICKABLE_LABEL_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
