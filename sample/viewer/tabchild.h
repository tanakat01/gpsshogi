#ifndef _TABCHILD_H
#define _TABCHILD_H
#include <qwidget.h>
#include "osl/player.h"
#include "osl/state/simpleState.h"

class TabChild : public QWidget
{
public:
  TabChild(QWidget *parent = 0, const char *name = 0) :
    QWidget(parent, name) {
  }
  virtual void forward() = 0;
  virtual void backward() = 0;
  virtual void toInitialState() = 0;
  virtual int moveCount() const = 0;
  virtual osl::Player turn() const = 0;
  virtual const osl::state::SimpleState& getState() const = 0;
  virtual void toggleOrientation() = 0;
};

#endif // _TABCHILD_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
