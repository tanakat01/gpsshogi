// akukei.cc
// 悪形チェック の項目を評価関数がどの程度みたしているか
// http://plaza9.mbn.or.jp/~kfend/inside_kfend/bad_shape.html
#include "osl/piecePairEval.h"
#include "osl/bitSimpleState.h"
#include "osl/record/csaString.h"
#include "osl/kanjiPrint.h"
#include <iostream>
#include <cstdlib>
#include <cstdio>
#include <unistd.h>

void usage(const char *prog)
{
  using namespace std;
  cerr << "Usage: " << prog << " [-v] -w weight-filename \n"
       << endl;
  exit(1);
}

using namespace osl;
#define POS(x,y) newPosition(x,y)

void showPiece(Piece piece)
{
  const Player player = getOwner(piece);
  const Ptype ptype = getPtype(piece);
  const Position pos = getPosition(piece);
  std::cout << ((player == BLACK) ? "▲" : "△")
	    << getX(pos) << getY(pos)
	    << KanjiPrint::kanji(newPtypeO(BLACK, ptype));
}

bool verbose = false;
void showRelation(Piece pi,Piece pj,int val)
{
  showPiece(pi);
  std::cout << " ";
  showPiece(pj);
  std::cout << " " << val << "\n";
}

template <class PositionSelect>
int restrictedValue(const BitSimpleState& state, PositionSelect selector,
		    bool show=false)
{
  int val = 0;
  for (int i=0;i<PIECE_SIZE;i++)
  {
    const Piece pi = state.getPieceOf(i);
    const Position posi = getPosition(pi);
    if (! selector(posi))
      continue;
    for (int j=i;j<PIECE_SIZE;j++)
    {
      const Piece pj = state.getPieceOf(j);
      const Position posj = getPosition(pj);
      if (! selector(posj))
	continue;
      const int rval = piecePairEvalTable.valueOf(pi,pj);
      if (show)
	showRelation(pi,pj,rval);
      val += rval;
    }
  }
  return val;
}

struct RangeSelector
{
  static const bool debug = false;
  int xmin, ymin, xmax, ymax;
  bool useOffBoard;
  RangeSelector(int xmin, int ymin, int xmax, int ymax, bool useOffBoard) 
    : xmin(xmin), ymin(ymin), xmax(xmax), ymax(ymax), useOffBoard(useOffBoard)
  {
    assert(xmin <= xmax);
    assert(ymin <= ymax);
  }
  bool operator()(Position pos)
  {
    if (isOffBoard(pos))
      return useOffBoard;
    const int x = getX(pos), y = getY(pos);
    const bool selected =  (xmin <= x) && (x <= xmax)
      && (ymin <= y) && (y <= ymax);
    if ((! selected) && debug)
      std::cerr << "skip " << pos << "\n";
    return selected;
  }
};


template <class PositionSelect>
int diffWithMove(BitSimpleState& state, Move m, PositionSelect selector)
{
  const int prevVal = restrictedValue(state, selector);
  if (! m)			// MOVE_INVALID
    return prevVal;
  DoUndoMoveLock lock(state, m);
  const int newVal  = restrictedValue(state, selector, verbose);
  return newVal - prevVal;
}

void showMove(BitSimpleState& state, Move m, const RangeSelector& range)
{
  csaShow(std::cout, m);
  std::cout << " " << diffWithMove(state, m, range) << "\n";
}

void testfig1()
{
  BitSimpleState state(CsaString(
			 "P1-OU *  *  *  *  *  * -KE-KY\n"
			 "P2 *  *  *  *  *  * -KI *  * \n"
			 "P3 *  *  *  * -FU-FU-GI-FU-FU\n"
			 "P4 *  *  *  *  *  * -FU *  * \n"
			 "P5 *  *  *  *  *  *  *  *  * \n"
			 "P6 *  *  *  * +GI *  * +HI * \n"
			 "P7 *  *  *  * +FU+FU+FU * +FU\n"
			 "P8 *  *  *  *  *  *  *  *  * \n"
			 "P9+OU *  *  *  *  *  * +KE+KY\n"
			 "P+00AL\n"
			 "+\n").getInitialState());  
  RangeSelector range(1,1,5,9,false);
  std::cout << "\ntestfig1 " << diffWithMove(state, MOVE_INVALID, range) << "\n";

  const Move m36hi = newMove(POS(2,6),POS(3,6),ROOK,PTYPE_EMPTY,false,BLACK);
  showMove(state, m36hi, range);
  
  const Move m46hi = newMove(POS(2,6),POS(4,6),ROOK,PTYPE_EMPTY,false,BLACK);
  showMove(state, m46hi, range);

  const Move m27hi = newMove(POS(2,6),POS(2,7),ROOK,PTYPE_EMPTY,false,BLACK);
  showMove(state, m27hi, range);

  const Move m25fu = newDrop(POS(2,5),PAWN,BLACK);
  showMove(state, m25fu, range);

  const Move m16fu = newMove(POS(1,7),POS(1,6),PAWN,PTYPE_EMPTY,false,BLACK);
  showMove(state, m16fu, range);

  const Move m36fu = newMove(POS(3,7),POS(3,6),PAWN,PTYPE_EMPTY,false,BLACK);
  showMove(state, m36fu, range);

  const Move m46fu = newMove(POS(4,7),POS(4,6),PAWN,PTYPE_EMPTY,false,BLACK);
  showMove(state, m46fu, range);
}

void testfig2()
{
  BitSimpleState state(CsaString(
			 "P1-OU *  *  *  *  *  *  *  * \n"
			 "P2 *  *  *  *  *  *  *  *  * \n"
			 "P3 *  *  *  *  *  *  *  *  * \n"
			 "P4 *  *  *  *  *  *  *  *  * \n"
			 "P5 *  *  *  *  *  *  *  *  * \n"
			 "P6 *  * +FU *  *  *  *  *  * \n"
			 "P7+FU+FU-UM+FU+FU *  *  *  * \n"
			 "P8 * +GI+KI *  *  *  *  *  * \n"
			 "P9+KY+KE * +OU *  *  *  *  * \n"
			 "P+00AL\n"
			 "+\n").getInitialState());  
  RangeSelector range(5,6,9,9,false);
  if (! verbose)
    std::cout << "\ntestfig2 " << diffWithMove(state, MOVE_INVALID, range) << "\n";

  const Move m77gi = newMove(POS(8,8),POS(7,7),SILVER,PBISHOP,false,BLACK);
  showMove(state, m77gi, range);
  if (! verbose)
  {
    const Move m77ki = newMove(POS(7,8),POS(7,7),GOLD,PBISHOP,false,BLACK);
    showMove(state, m77ki, range);

    const Move m77ke = newMove(POS(8,9),POS(7,7),KNIGHT,PBISHOP,false,BLACK);
    showMove(state, m77ke, range);
  }
}

void testfig3common(const char *title, const RangeSelector& range)
{
  BitSimpleState state(HIRATE);  
  std::cout << "\n" << title << " "  
	    << diffWithMove(state, MOVE_INVALID, range) << "\n";
  const Move m18hi = newMove(POS(2,8),POS(1,8),ROOK,PTYPE_EMPTY,false,BLACK);
  showMove(state, m18hi, range);

  const Move m26fu = newMove(POS(2,7),POS(2,6),PAWN,PTYPE_EMPTY,false,BLACK);
  showMove(state, m26fu, range);

  
  state.doMove(m18hi);
  state.changeTurn();
  
  const Move m28gi = newMove(POS(3,9),POS(2,8),SILVER,PTYPE_EMPTY,false,BLACK);
  showMove(state, m28gi, range);
}

void testfig3()
{
  RangeSelector range(1,6,4,9,false);
  testfig3common("testfig3", range);
}

void testfig3all()
{
  RangeSelector range(1,1,9,9,false);
  testfig3common("testfig3all", range);
}

void testfig4()
{
  BitSimpleState state(CsaString(
			 "P1-OU *  *  *  *  *  *  *  * \n"
			 "P2 *  *  *  *  *  *  *  *  * \n"
			 "P3 *  *  *  *  *  *  *  *  * \n"
			 "P4 *  *  *  *  *  *  *  *  * \n"
			 "P5 *  *  *  *  *  *  *  *  * \n"
			 "P6 *  *  *  *  *  *  *  * +FU\n"
			 "P7 *  *  *  * +FU+FU+FU+FU * \n"
			 "P8 *  *  *  * +KI * +GI+OU * \n"
			 "P9 *  *  *  *  * +KI * +KE+KY\n"
			 "P+00AL\n"
			 "+\n").getInitialState());  
  RangeSelector range(1,6,5,9,false);
  std::cout << "\ntestfig4 "  << diffWithMove(state, MOVE_INVALID, range) << "\n";

  const Move m39ou = newMove(POS(2,8),POS(3,9),KING,PTYPE_EMPTY,false,BLACK);
  showMove(state, m39ou, range);

  const Move m26fu = newMove(POS(2,7),POS(2,6),PAWN,PTYPE_EMPTY,false,BLACK);
  showMove(state, m26fu, range);

  const Move m56fu = newMove(POS(5,7),POS(5,6),PAWN,PTYPE_EMPTY,false,BLACK);
  showMove(state, m56fu, range);

  const Move m46fu = newMove(POS(4,7),POS(4,6),PAWN,PTYPE_EMPTY,false,BLACK);
  showMove(state, m46fu, range);
}

void test1()
{
  BitSimpleState state(CsaString(
			 "P1-KY-KE *  *  *  * -KI-KE-OU\n"
			 "P2 * -HI *  *  *  * -KI-GI-KY\n"
			 "P3 *  * +NG *  * -FU * -FU-FU\n"
			 "P4-FU *  * -FU-FU *  *  *  * \n"
			 "P5+KA-FU *  * +GI * -KA *  * \n"
			 "P6 *  * -FU+FU *  *  *  * +FU\n"
			 "P7+FU+FU *  * +FU+FU * +FU * \n"
			 "P8 *  *  * +HI * +KI * +GI+KY\n"
			 "P9+KY+KE *  *  *  * +KI+KE+OU\n"
			 "P+00FU00FU\n"
			 "P-00FU\n"
			 "-\n").getInitialState());  
  RangeSelector allRange(1,1,9,9,true);
  std::cout << "\ntest1 " << diffWithMove(state, MOVE_INVALID, allRange) << "\n";

  const Move m92hi = newMove(POS(8,2),POS(9,2),ROOK,PTYPE_EMPTY,false,WHITE);
  // 結果は同じ std::cout << PiecePairEval::diffWithMove(state, m92hi) << "\n";
  showMove(state, m92hi, allRange);
  
  const Move m42hi = newMove(POS(8,2),POS(4,2),ROOK,PTYPE_EMPTY,false,WHITE);
  showMove(state, m42hi, allRange);

  // hot move なので参考記録
  const Move m38fu = newDrop(POS(3,8),PAWN,WHITE);
  showMove(state, m38fu, allRange);
}


int main(int argc, char **argv)
{
  nice(20);

  const char *program_name = argv[0];
  bool error_flag = false;
  extern char *optarg;
  extern int optind;
  char c;

  const char *input_filename = 0;
  while ((c = getopt(argc, argv, "w:vh")) != EOF)
  {
    switch(c)
    {
    case 'w':   input_filename = optarg;
      break;
    case 'v':   verbose = true;
      break;
    default:	error_flag = true;
    }
  }
  argc -= optind;
  argv += optind;
  if (error_flag || (! input_filename))
    usage(program_name);

  const bool success = piecePairEvalTable.loadFromBinaryFile(input_filename);
  assert(success);
  if (! success)
    abort();
  if (! verbose)
    testfig1();
  testfig2();
  if (! verbose)
  {
    testfig3();
    testfig3all();
    testfig4();
    test1();
  }
  return 0;
}
/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
