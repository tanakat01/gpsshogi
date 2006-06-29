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
#include <string>
#include <iostream>
#include <cstdlib>
#include <unistd.h>

void usage(const char *prog)
{
  using namespace std;
  cerr << "Usage: " << prog << " [-A] [-N #records] [-f input_file] [-o output_prefix] "
       << "-A consider all legal moves (default unique moves for each bucket of category) \n"
       << endl;
  exit(1);
}

using namespace osl;
using namespace osl::category;

template <class MoveGeneratorList>
void analyze(const char *output_prefix, 
	     size_t loop_count, const char *kisen_file_name,
	     bool consider_all);

int main(int argc, char **argv)
{
  const char *program_name = argv[0];
  bool error_flag = false;
  size_t loop_count = 0;
  const char *output_prefix = "";
  int category_list = 0;
  bool consider_all = false;

  const char *kisen_file_name = "../../data/kisen/01.kif";

  extern char *optarg;
  extern int optind;
  char c;
  while ((c = getopt(argc, argv, "AC:N:o:f:vh")) != EOF)
  {
    switch(c)
    {
    case 'A':	consider_all = true;
      break;
    case 'C':	category_list = atoi(optarg);
      break;
    case 'N':   loop_count= atoi(optarg);
      break;
    case 'o':	output_prefix = optarg;
      break;
    case 'f':
      kisen_file_name = optarg;
      break;
    default:	error_flag = true;
    }
  }
  argc -= optind;
  argv += optind;
  if (error_flag)
    usage(program_name);
  switch (category_list)
  {
  case 0:
    analyze<StandardMoveGenerator>(output_prefix, loop_count,kisen_file_name,
				   consider_all);
    break;
  case 1:
    analyze<FWMoveGen>(output_prefix, loop_count, kisen_file_name,
		       consider_all);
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
  vector<CategoryHistogram*> table;
  bool consider_all;
  CategoryTable(bool consider_all);
  vector<std::string> names;

  /** @return end id */
  template <class Head,class Tail>
  int initCategoryList(int id, CategoryList<Head,Tail>);
private:
  template <class Category>
  int initCategoryOne(int id, Category, Int2Type<true>, Int2Type<true>)
  {
    // Classify
    return initSubCategory(id, Category());
  }
  template <class SubCategories>
  int initSubCategory(int id, Classify<SubCategories>)
  {
    return initCategoryList(id, SubCategories());
  }
  template <class Category>
  int initCategoryOne(int id, Category, Int2Type<false>, Int2Type<false>)
  {
    // normal 
    table.push_back(new CategoryHistogram(Category::probTable.indexMax()));
    names.push_back(Category::getName());
    assert(names.size() == table.size());
    assert((int)names.size() == id + 1);
    return id + 1;
  }
  template <class Category>
  int initCategoryOne(int id, Category, Int2Type<true>, Int2Type<false>)
  {
    // Classify but not SPECIAL
    assert(0); abort();
  }
  template <class Category>
  int initCategoryOne(int id, Category, Int2Type<false>, Int2Type<true>) { 
    // SPECIAL
    return id; 
  }
  int initCategoryList(int id, NullCategory) { return id; }

private:
  void adjust(CategoryHistogram& histogram, vector<int>& indices, 
	      int index_of_recorded_move);
  template <class Category>
  int analyzeSubCategoryOne(int id, Category, Int2Type<false>,
			    const CategoryEnv& env, 
			    MoveVector& moves, Move recorded, 
			    const vector<int>& piece_values, 
			    int& already_match)
  {
    if (Category::FirstMatchOnly && already_match)
      return id + 1;
    
    int index_of_recorded_move = -1; // not found
    vector<int> indices;
    indices.reserve(moves.size());
    for (size_t i=0; i<moves.size(); ++i)
    {
      const Move cur = moves[i];
      const int piece_value = piece_values[i];
      const std::pair<bool,size_t> r 
	= CategoryUtil<Category>::getIndexIf(env, cur, piece_value);
      if (r.first)
      {
	const size_t index = r.second;
	indices.push_back(index);
	if (cur == recorded)
	{
	  index_of_recorded_move = index;
	  ++already_match;
	}
      }
    }
    assert(names[id] == Category::getName());
    adjust(*table[id], indices, index_of_recorded_move);
    return id + 1;
  }
  template <class Category>
  int analyzeSubCategoryOne(int id, Category, Int2Type<true>,
			    const CategoryEnv&, MoveVector&, Move, 
			    const vector<int>&, int&)
  {
    return id;
  }

  template <class Head, class Tail>
  int analyzeSubCategoryList(int, CategoryList<Head,Tail>, const CategoryEnv& env, 
			     MoveVector& moves, Move recorded, 
			     const vector<int>& piece_values, 
			     int already_match);
  int analyzeSubCategoryList(int id, NullCategory, const CategoryEnv& env, 
			     const MoveVector&, Move recorded, 
			     const vector<int>&, int)
  {
    return id;
  }
  template <class SubCategories>
  int analyzeSubCategory(int id, Classify<SubCategories>,
			 const CategoryEnv& env, 
			 Move recorded)
  {
    MoveVector moves;
    move_action::Store store(moves);
    move_generator::AllMoves<NumEffectState,move_action::Store>::
      generateMoves(env.state->getTurn(), *env.state, store);
    vector<int> diffs(moves.size(), 0);
    for (size_t i=0; i<moves.size(); ++i)
    {
      const int diff = PieceEval::
	computeDiffAfterMoveForRP(*env.state, moves[i]);
      diffs[i] = diff;
    }
    return
      analyzeSubCategoryList(id, SubCategories(), env, moves, recorded, diffs, 0);
  }
  template <class Category>
  int analyzeCategoryOne(int, Category, Int2Type<false>, Int2Type<true>,
			 const CategoryEnv& env, Move recorded, bool&)
  {
    // Classify but not SPECIAL
    assert(0); abort();
  }
  template <class Category>
  int analyzeCategoryOne(int id, Category, Int2Type<false>, Int2Type<false>,
			 const CategoryEnv& env, Move recorded, 
			 bool& break_match)
  {
    MoveLogProbVector moves;	
    vector<int> indices(Move::MaxUniqMoves);
    CategoryUtil<Category>::generateWithIndex(env, moves, 
					      &*indices.begin());
    indices.resize(moves.size());
    int index_of_recorded_move = -1; // not found
    for (size_t i=0; i<moves.size(); ++i)
    {
      const Move cur = moves[i].getMove();
      if (cur == recorded)
	index_of_recorded_move = indices[i];
    }
    assert(names[id] == Category::getName());
    adjust(*table[id], indices, index_of_recorded_move);
    break_match = index_of_recorded_move >= 0;
    return id + 1;
  }
  template <class Category>
  int analyzeCategoryOne(int id, Category, Int2Type<true>, Int2Type<true>,
			 const CategoryEnv& env, Move recorded, bool&)
  {
    // Classify
    return analyzeSubCategory(id, Category(), env, recorded);
  }
  template <class Category>
  int analyzeCategoryOne(int id, Category, Int2Type<true>, Int2Type<false>,
			 const CategoryEnv& env, Move recorded, bool&)
  {
    // SPECIAL
    return id;
  }
  template <class Head, class Tail>
  void analyzeCategoryList(int id, CategoryList<Head,Tail>, 
			   const CategoryEnv& env, Move recorded)
  {
    bool break_match = false;
    const int next_id = 
      analyzeCategoryOne(id, Head(), 
			 Int2Type<Head::probType == category::SPECIAL>(),
			 Int2Type<Head::IsClassifier>(),
			 env, recorded, break_match);
    if (break_match)
      return;
    if (Head::IsKingEscape)
    {
      const Player turn = env.state->getTurn();
      if (EffectUtil::isKingInCheck(turn, *env.state))
	return;
    }
    analyzeCategoryList(next_id, Tail(), env, recorded);
  }
  void analyzeCategoryList(int, NullCategory, const CategoryEnv&, Move)
  {
    // StandardMoveGenerator の場合はここにこないが，
    // FWMoveGen の場合は来る
  }
public:
  void analyze(const NumEffectState& state, const MoveStack& history, Move m);
  void show(const std::string& output) const;
};

template <class MoveGeneratorList>
CategoryTable<MoveGeneratorList>::CategoryTable(bool c)
  : consider_all(c)
{
  std::cerr << "unique mode: " << std::boolalpha << !c << "\n";
  initCategoryList(0, MoveGeneratorList());
}

template <class MoveGeneratorList>
template <class Head,class Tail>
int CategoryTable<MoveGeneratorList>::
initCategoryList(int id, CategoryList<Head,Tail>)
{
  const int next_id
    = initCategoryOne(id, Head(), 
		      Int2Type<Head::IsClassifier>(),
		      Int2Type<Head::probType == category::SPECIAL>());
  return initCategoryList(next_id, Tail());
}

template <class MoveGeneratorList>
void CategoryTable<MoveGeneratorList>::
analyze(const NumEffectState& state, const MoveStack& history, Move recorded)
{
  const CategoryEnv env(&state, CategoryTraits::maxProb(), &history);
  analyzeCategoryList(0, MoveGeneratorList(), env, recorded);
}

template <class MoveGeneratorList>
template <class Head, class Tail>
int CategoryTable<MoveGeneratorList>::
analyzeSubCategoryList(int id, CategoryList<Head,Tail>, 
		       const CategoryEnv& env, 
		       MoveVector& moves, Move recorded, 
		       const vector<int>& piece_values, 
		       int already_match)
{
  const int next_id =
    analyzeSubCategoryOne(id, Head(), 
			  Int2Type<Head::probType == category::SPECIAL>(),
			  env, moves, recorded, piece_values, 
			  already_match);
  return 
    analyzeSubCategoryList(next_id, Tail(), env, moves, recorded, piece_values, 
			   already_match);
}

template <class MoveGeneratorList>
void CategoryTable<MoveGeneratorList>::
adjust(CategoryHistogram& histogram, vector<int>& indices, 
       int index_of_recorded_move)
{
  if (indices.empty())
    return;
  vector<int>::iterator last = indices.end();
  if (! consider_all)
  {
    std::sort(indices.begin(), indices.end());
    last = std::unique(indices.begin(), indices.end());
  }
  bool found = false;
  for (vector<int>::iterator p=indices.begin(); p!=last; ++p)
  {
    stat::Probability& target = histogram.data[*p];
    target.denominator++;
    if ((! found) && (*p == index_of_recorded_move))
    {
      target.numerator++;
      found = true;
    }
  }
}

template <class MoveGeneratorList>
void CategoryTable<MoveGeneratorList>::show(const std::string& output) const
{
  for (size_t i=0; i<table.size(); ++i)
  {
    std::string filename = output;
    filename += names[i];
    filename += ".txt";
    std::ofstream os(filename.c_str());
    std::cerr << names[i] << "\n";
    const CategoryHistogram& histo = *table[i];
    for (size_t i=0; i<histo.length; ++i)
    {
      const int logProb = static_cast<int>(histo.data[i].logProb());
      os << std::min(2000, logProb) << "\n";
    }
  }
}

template <class MoveGeneratorList>
void analyze(const char *output_prefix, 
	     size_t loop_count, const char *kisen_file_name, 
	     bool consider_all)
{
  CategoryTable<MoveGeneratorList> table(consider_all);
  KisenFile kisen_file(kisen_file_name);
  if (loop_count==0)
    loop_count=kisen_file.size();
  for (size_t i=0;i<loop_count;i++)
  {
    if (i % 10000 == 0)
      std::cerr << "\nprocessing " << i << "-" << i+10000 << " th record\n";

    NumEffectState state(kisen_file.getInitialState());
    const vector<Move> moves=kisen_file.getMoves(i);
    MoveStack history;
    for (size_t j=0;j<moves.size();j++)
    {
      const Position opponent_king 
	= state.getKingPosition(alt(state.getTurn()));

      // 自分の手番で相手の王が利きがある => 直前の手が非合法手
      if (state.hasEffectBy(state.getTurn(),opponent_king))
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
