#include "bigram.h"

#include "osl/pieceStand.h"
#include "osl/category/categoryEnv.h"
#include "osl/category/bigramPosition.h"
#include "osl/category/classify.h"
#include "osl/category/classify.tcc"
#include "osl/container/moveLogProbVector.h"
#include "osl/state/numEffectState.h"
#include "osl/stl/vector.h"
#include "gpsshogi/gui/util.h"

BigramList::BigramList(bool samePlayer, QWidget *parent, const char *name)
  : QListView(parent, name), samePlayer(samePlayer)
{
  addColumn("Move");
  addColumn("Probability");
  setSorting(1, true);
}

class BigramItem : public QListViewItem
{
public:
  BigramItem(QListView *parent, osl::Move m, int v)
    : QListViewItem(parent, gpsshogi::gui::Util::moveToString(m),
		    QString("%1").arg(v)),
      move(m), value(v) {
  }
  int compare(QListViewItem *i, int col, bool ascending) const;
private:
  osl::Move move;
  int value;
};

int BigramItem::compare(QListViewItem *i, int col, bool ascending) const
{
  if (col == 1)
  {
    BigramItem *mi = (BigramItem *)i;
    if (value == mi->value)
      return 0;
    else if (value < mi->value)
      return -1;
    else
      return 1;
  }
  else
    return key(col, ascending).compare(i->key(col, ascending));
}

void BigramList::update(const osl::state::SimpleState& sstate,
			const osl::container::MoveStack& history)
{
  clear();
  osl::state::NumEffectState state(sstate);
  osl::category::CategoryEnv env(&state, osl::category::CategoryTraits::maxProb(),
				 &history);
  osl::container::MoveLogProbVector moves;
  if (samePlayer)
  {
    osl::category::Classify<osl::category::CategoryList<osl::category::SamePlayerBigramPosition,
      osl::category::NullCategory> >::generate(env, moves);
  }
  else
  {
    osl::category::Classify<osl::category::CategoryList<osl::category::BigramPosition,
      osl::category::NullCategory> >::generate(env, moves);
  }

  for (size_t i = 0; i < moves.size(); i++)
  {
    new BigramItem(this,
		   moves[i].getMove(),
		   moves[i].getLogProb());
  }
}
