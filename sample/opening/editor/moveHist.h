#ifndef _MOVEHIST_H
#define _MOVEHIST_H
#include <qlistbox.h>
#include "osl/stl/vector.h"
#include "osl/move.h"
#include "osl/state/simpleState.h"

class MoveHistItem : public QListBoxText
{
public:
  MoveHistItem(osl::Move m);
  osl::Move getMove() const {
    return move;
  }
private:
  osl::Move move;
};

class MoveHist : public QListBox
{
Q_OBJECT
public:
  MoveHist(QWidget *parent = 0, const char *name = 0, WFlags f = 0);
signals:
  void selected(osl::SimpleState state);
public slots:
  void add(osl::Move m);
  void back();
  void forward();
  void initialState();
private slots:
  void update(int index);
private:
  void updateToEnd();

  osl::vector<osl::Move> redo;
};

#endif // _MOVEHIST_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
