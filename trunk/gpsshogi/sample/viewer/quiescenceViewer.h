#ifndef _QUIESCENSE_VIEWER_H
#define _QUIESCENSE_VIEWER_H
#include "boardAndListTabChild.h"
#include "osl/state/simpleState.h"
#include "osl/state/hashEffectState.h"
#include "osl/search/simpleHashTable.h"
#include "osl/game_playing/gameState.h"

namespace osl
{
  namespace search
  {
    class SimpleHashRecord;
    class SimpleHashTable;
  }
}

class QuiescenceItem;
class QListView;

class QuiescenceViewer : public BoardAndListTabChild
{
public:
  QuiescenceViewer(QWidget *parent = 0, const char *name = 0);
  bool analyze(const osl::state::SimpleState& s,
	       const osl::stl::vector<osl::Move>& moves);
  template <class Eval>
  void analyze(const osl::state::SimpleState& state, const osl::Move last_move);
  const osl::search::SimpleHashRecord *selectedRecord();
private:
  void addItem(QuiescenceItem *parent,
	       const osl::hash::HashKey& key,
	       const osl::search::SimpleHashTable *table,
	       const osl::search::SimpleHashRecord *record);
  QListView *rootView;
};
#endif // _QUIESCENCE_VIEWER_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
