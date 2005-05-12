#ifndef _BIGRAM_H
#define _BIGRAM_H
#include <qlistview.h>
#include "osl/state/simpleState.h"
#include "osl/container/moveStack.h"

class BigramMove;

class BigramList : public QListView
{
public:
  BigramList(bool samePlayer, QWidget *parent = 0, const char *name = 0);
  void update(const osl::state::SimpleState& state,
	      const osl::container::MoveStack& history);
private:
  bool samePlayer;
};

#endif // _BIGRAM_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
