#ifndef _MOVELIST_H
#define _MOVELIST_H
#include <qlistbox.h>
#include "osl/state/simpleState.h"
#include "osl/stl/vector.h"

class MoveList : public QListBox
{
Q_OBJECT
public:
  MoveList(QWidget *parent = 0,
	   const char *name = 0, WFlags flags = 0);
  void setState(const osl::state::SimpleState& initialState,
		const osl::vector<osl::Move>& m,
		const osl::vector<int>& t);
  osl::Move getMove(unsigned int n) const;
  void pushMove(osl::Move move);
  int getTime(unsigned int n) const;
  size_t numMoves() const;
private:
  osl::SimpleState state;
  osl::vector<osl::Move> moves;
  osl::vector<int> timeList;
};

#endif // _MOVELIST_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
