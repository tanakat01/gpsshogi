#include "osl/category/standardMoveGenerator.h"
#include "osl/category/fWMoveGen.h"
#include "osl/category/categoryUtil.h"
#include "osl/move_generator/allMoves.h"
#include "osl/stat/probability.h"
#include "osl/record/kisen.h"
#include "osl/state/numEffectState.h"
#include "osl/container/moveStack.h"
#include "osl/effect_util/effectUtil.h"
#include "osl/apply_move/applyMove.h"

#include <boost/scoped_array.hpp>
#include <map>
#include <string>
#include <iostream>
#include <cstdlib>
#include <unistd.h>

void usage(const char *prog)
{
  using namespace std;
  cerr << "Usage: " << prog << " [-N #records] [-o output_prefix] "
       << endl;
  exit(1);
}

using namespace osl;
using namespace osl::category;

template <class MoveGeneratorList>
void analyze(const char *output_prefix, 
	     size_t loopCount, const char *kisen_file_name);

int main(int argc, char **argv)
{
  const char *program_name = argv[0];
  bool error_flag = false;
  size_t loopCount = 0;
  const char *output_prefix = "";
  int category_list = 0;

  extern char *optarg;
  extern int optind;
  char c;
  while ((c = getopt(argc, argv, "C:N:o:vh")) != EOF)
  {
    switch(c)
    {
    case 'C':	category_list = atoi(optarg);
      break;
    case 'N':   loopCount= atoi(optarg);
      break;
    case 'o':	output_prefix = optarg;
      break;
    default:	error_flag = true;
    }
  }
  argc -= optind;
  argv += optind;
  if (error_flag)
    usage(program_name);
  const char *kisen_file_name = "../../data/kisen/01.kif";
  switch (category_list)
  {
  case 0:
    analyze<StandardMoveGenerator>(output_prefix, loopCount,kisen_file_name);
    break;
  case 1:
    analyze<FWMoveGen>(output_prefix, loopCount, kisen_file_name);
    break;
  default:
    std::cerr << "unknown category list number " << category_list << "\n";
    return 1;
  }
}

// ------
// TODO: 以下は libgpsshogi.a に移動してテストケースを書くべき
/**
 * 各カテゴリ毎のデータ
 */
struct CategoryHistogram
{
  boost::scoped_array<stat::Probability> data;
  size_t length;
  explicit CategoryHistogram(size_t len) 
    : data(new stat::Probability[len]), length(len)
  {
  }
};

/**
 * 実現確率調査
 */
template <class MoveGeneratorList>
struct CategoryTable
{
  typedef std::map<std::string,CategoryHistogram*> map_t;
  map_t table;
  CategoryTable();
  template <class Head,class Tail>
  void initCategoryList(CategoryList<Head,Tail>)
  {
    initCategory(Head());
    initCategoryList(Tail());
  }
  template <class SubCategories>
  void initCategory(Classify<SubCategories>)
  {
    initCategoryList(SubCategories());
  }
  template <class Category>
  void initCategory(Category)
  {
    table[Category::getName()] = new CategoryHistogram(Category::probTable.indexMax());
  }
  void initCategoryList(NullCategory) {}

  template <class Head, class Tail>
  void analyzeSubCategoryList(CategoryList<Head,Tail>, const CategoryEnv& env, 
			      Move cur, Move recorded, int pieceValue, int alreadyMatch)
  {
    if ((! Head::firstMatchOnly)
	|| (alreadyMatch == 0))
    {
      const std::pair<bool,size_t> r 
	= CategoryUtil<Head>::getIndexIf(env, cur, pieceValue);
      if (r.first)
      {
	stat::Probability& target = 
	  table[Head::getName()]->data[r.second];
	target.denominator++;
	if (cur == recorded)
	{
	  target.numerator++;
	  ++alreadyMatch;
	  // return;
	}
      }
    }
    analyzeSubCategoryList(Tail(), env, cur, recorded, pieceValue, alreadyMatch);
  }
  void analyzeSubCategoryList(NullCategory, const CategoryEnv& env, 
			      Move cur, Move recorded, int pieceValue, int)
  {
  }
  template <class SubCategories>
  void analyzeCategoryList(CategoryList<Classify<SubCategories>,NullCategory>,
			   const CategoryEnv& env, 
			   Move recorded)
  {
    MoveVector moves;
    move_action::Store store(moves);
    move_generator::AllMoves<NumEffectState,move_action::Store>::
      generateMoves(env.state->getTurn(), *env.state, store);
    for (size_t i=0; i<moves.size(); ++i)
    {
      const int diff = PieceEval::
	computeDiffAfterMoveForRP(*env.state, moves[i]);
      analyzeSubCategoryList(SubCategories(), env, moves[i], recorded, diff, 0);
    }
  }
  template <class Head, class Tail>
  void analyzeCategoryList(CategoryList<Head,Tail>, const CategoryEnv& env, 
			   Move recorded)
  {
    MoveLogProbVector moves;	
    vector<int> indices(Move::MaxUniqMoves);
    CategoryUtil<Head>::generateWithIndex(env, moves, &*indices.begin());
    bool found = false;
    for (size_t i=0; i<moves.size(); ++i)
    {
      const Move cur = moves[i].getMove();
      stat::Probability& target = 
	table[Head::getName()]->data[indices[i]];
      target.denominator++;
      if (cur == recorded)
      {
	target.numerator++;
	found = true;
      }
    }
    if (found)
      return;
    if (Head::isKingEscape)
    {
      const Player turn = env.state->getTurn();
      if (EffectUtil::isKingInCheck(turn, *env.state))
	return;
    }
    analyzeCategoryList(Tail(), env, recorded);
  }
  void analyzeCategoryList(NullCategory, const CategoryEnv&, Move)
  {
    // StandardMoveGenerator の場合はここにこないが，
    // FWMoveGen の場合は来る
  }
  void analyze(const NumEffectState& state, const MoveStack& history, Move m);
  void show(const std::string& output) const;
};

template <class MoveGeneratorList>
CategoryTable<MoveGeneratorList>::CategoryTable()
{
  initCategoryList(MoveGeneratorList());
}

template <class MoveGeneratorList>
void CategoryTable<MoveGeneratorList>::
analyze(const NumEffectState& state, const MoveStack& history, Move recorded)
{
  const CategoryEnv env(&state, CategoryTraits::maxProb(), &history);
  analyzeCategoryList(MoveGeneratorList(), env, recorded);
}

template <class MoveGeneratorList>
void CategoryTable<MoveGeneratorList>::show(const std::string& output) const
{
  for (map_t::const_iterator p=table.begin(); p!=table.end(); ++p)
  {
    std::string filename = output;
    filename += p->first;
    filename += ".txt";
    std::ofstream os(filename.c_str());
    std::cerr << p->first << "\n";
    const CategoryHistogram& histo = *(p->second);
    for (size_t i=0; i<histo.length; ++i)
    {
      const int logProb = static_cast<int>(histo.data[i].logProb());
      // os << i << "\t" <<;
      os << std::min(2000, logProb) << "\n";
    }
  }
}

template <class MoveGeneratorList>
void analyze(const char *output_prefix, 
	     size_t loopCount, const char *kisen_file_name)
{
  CategoryTable<MoveGeneratorList> table;
  KisenFile kisenFile(kisen_file_name);
  if (loopCount==0)
    loopCount=kisenFile.size();
  for (size_t i=0;i<loopCount;i++)
  {
#if 0
    if (i < 14616)
      continue;			// 256手まで到達?
    // bug
    if (i==172518) 
      continue;
#endif
    if (i % 10000 == 0)
      std::cerr << "\nprocessing " << i << "-" << i+10000 << " th record\n";

    NumEffectState state(kisenFile.getInitialState());
    const vector<Move> moves=kisenFile.getMoves(i);
    MoveStack history;
    for (size_t j=0;j<moves.size();j++)
    {
      const Position opKingPosition 
	= state.getKingPosition(alt(state.getTurn()));

      // 自分の手番で相手の王が利きがある => 直前の手が非合法手
      if (state.hasEffectBy(state.getTurn(),opKingPosition))
      {
	std::cerr << "e"; // state;
	break;
      }
      if (j<2)
	goto next;
      table.analyze(state, history, moves[j]);
    next:
      ApplyMoveOfTurn::doMove(state, moves[j]);
      history.push(moves[j]);
    }
  }
  std::cerr <<"\n";
  table.show(output_prefix);
}

// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
