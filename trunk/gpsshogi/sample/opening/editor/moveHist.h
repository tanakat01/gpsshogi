#ifndef _MOVEHIST_H
#define _MOVEHIST_H
#include <qlistbox.h>
#include "osl/move.h"
#include "osl/simpleState.h"

class MoveHist : public QListBox
{
Q_OBJECT
public:
  MoveHist(QWidget *parent = 0, const char *name = 0, WFlags f = 0);
  osl::Move getMove(int index);
signals:
  void selected(osl::SimpleState state);
public slots:
  void add(osl::Move m);
  void back();
private slots:
  void update(int index);
};

#endif // _MOVEHIST_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
