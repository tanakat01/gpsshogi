#ifndef _BIGRAM_H
#define _BIGRAM_H
#include <qlistview.h>
#include "osl/state/simpleState.h"
#include <boost/scoped_ptr.hpp>

class BigramMove;

class BigramList : public QListView
{
public:
  BigramList(const char *filename, QWidget *parent = 0, const char *name = 0);
  void update(const osl::state::SimpleState& state, osl::Move move);
private:
  boost::scoped_ptr<BigramMove> bigramMove;
};

#endif // _BIGRAM_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
