#include "bigram.h"

#include "osl/state/simpleState.h"
#include "osl/stl/vector.h"
#include "gpsshogi/gui/util.h"
#include "osl/pieceStand.h"

#include <fstream>
#include <map>
#include <iostream>
#include <boost/scoped_ptr.hpp>

struct FreqEntry
{
  FreqEntry(int m1, int m2, int frequency)
    : m1(m1), m2(m2), frequency(frequency) {
  }
  int m1, m2, frequency;
};

class BigramEntry
{
public:
  BigramEntry() {
  }
  void add(int m1, int m2, int frequency) {
    positions.push_back(FreqEntry(m1, m2, frequency));
  }
  void getMoves(const osl::state::SimpleState& state,
		osl::stl::vector<osl::Move>& moves,
		osl::stl::vector<int>& frequencies)
  {
    for (size_t i = 0; i < positions.size(); i++)
    {
      int x1, x2, y1, y2;

      x1 = positions[i].m1 / 10;
      y1 = positions[i].m1 % 10;
      x2 = positions[i].m2 / 10;
      y2 = positions[i].m2 % 10;

      if (x1 == 0)
      {
	osl::Position dest(x2, y2);
	if (!state.getPieceAt(dest).isEmpty())
	  continue;

	osl::Ptype pt = osl::PieceStand::order[y1];
	osl::Player player = state.getTurn();
	int count = state.countPiecesOnStand(player, pt);
	if (count > 0)
	{
	  osl::Move move(osl::Position::STAND(), dest,
			 pt, osl::PTYPE_EMPTY,
			 false, state.getTurn());
	  if (state.isValidMove(move, false))
	  {
	    moves.push_back(move);
	    frequencies.push_back(positions[i].frequency);
	  }
	}
	continue;
      }

      osl::Position p1(x1, y1);
      osl::Position p2(x2, y2);
      osl::Piece piece = state.getPieceAt(p1);
      if (!piece.isEmpty() && state.getPieceAt(p2).ptype() != osl::KING)
      {
	osl::Move m(p1, p2,
		    piece.ptype(),
		    state.getPieceAt(p2).ptype(),
		    false, state.getTurn());
	if (state.isValidMove(m, false))
	{
	  moves.push_back(m);
	  frequencies.push_back(positions[i].frequency);
	}
	// check promote moves
      }
    }
  }
private:
  osl::stl::vector<FreqEntry> positions;
};

class BigramMove
{
public:
  BigramMove(const char *filename) :
    data(new std::map<int, BigramEntry>) {
    for (size_t i = 0; i < osl::PieceStand::order.capacity(); i++)
    {
      pieceMap[osl::PieceStand::order[i]] = i;
    }
    std::ifstream is(filename);
    while (true)
    {
      int p1, p2, p3, p4, frequency;
      is >> p1;
      is >> p2;
      is >> p3;
      is >> p4;
      is >> frequency;
      if (is.eof())
	break;
      add(p1, p2, p3, p4, frequency);
    }
  }
  void getMoves(const osl::state::SimpleState& state,
		osl::Move prevMove,
		osl::stl::vector<osl::Move>& moves,
		osl::stl::vector<int>& frequencies);
private:
  void add(int p1, int p2, int p3, int p4, int freqency);
  boost::scoped_ptr<std::map<int, BigramEntry> >data;
  int pieceMap[osl::PTYPE_MAX];
};

BigramList::BigramList(const char *filename, QWidget *parent, const char *name)
  : QListView(parent, name), bigramMove(new BigramMove(filename))
{
  addColumn("Move");
  addColumn("Frequency");
  setSorting(1, false);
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

void BigramMove::add(int p1, int p2, int p3, int p4, int frequency)
{
  (*data)[p1 * 100 + p2].add(p3, p4, frequency);
}

void BigramMove::getMoves(const osl::state::SimpleState& state,
			  osl::Move prevMove,
			  osl::stl::vector<osl::Move>& moves,
			  osl::stl::vector<int>& frequencies)
{
  int x1, y1, x2, y2;
  if (prevMove.from().isPieceStand())
  {
    x1 = 0;
    y1 = pieceMap[osl::unpromote(prevMove.ptype())];
  }
  else {
    x1 = prevMove.from().x();
    y1 = prevMove.from().y();
  }
  x2 = prevMove.to().x();
  y2 = prevMove.to().y();

  int p1, p2;

  p1 = x1 * 10 + y1;
  p2 = x2 * 10 + y2;

  (*data)[p1 * 100 + p2].getMoves(state, moves, frequencies);
}

void BigramList::update(const osl::state::SimpleState& state,
			osl::Move prevMove)
{
  clear();
  if (! prevMove.isPass())
  {
    osl::stl::vector<osl::Move> moves;
    osl::stl::vector<int> frequencies;
    bigramMove->getMoves(state, prevMove, moves, frequencies);
    for (size_t i = 0; i < moves.size(); i++)
    {
      new BigramItem(this,
		     moves[i],
		     frequencies[i]);
    }
  }
}
