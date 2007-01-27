#include "osl/record/csaRecord.h"
#include "osl/container/moveStack.h"
#include "osl/category/standardMoveGenerator.h"
#include "osl/category/analyzer/categoryMoveVector.h"

#include <iostream>
#include <algorithm>

int main(int argc, char **argv)
{
  for (int i = 1; i < argc; i++)
  {
    osl::record::csa::CsaFile csa(argv[i]);
    osl::container::MoveStack history;
    osl::state::NumEffectState state(csa.getInitialState());
    osl::category::CategoryEnv env(&state, 2000, &history);

    osl::stl::vector<osl::Move> moves;
    osl::stl::vector<int> dummy_time;

    csa.getRecord().getMoves(moves, dummy_time);

    osl::stl::vector<std::pair<int, std::string> > categories;

    osl::category::analyzer::CategoryMoveVector categoryMoves;
    categoryMoves.generateAndSetDetailed<osl::category::StandardMoveGenerator>(env);
    for (osl::category::analyzer::CategoryMoveVector::const_iterator p =
	   categoryMoves.begin();
	 p != categoryMoves.end(); p++)
    {
      for (osl::container::MoveLogProbVector::const_iterator q =
	     p->moves.begin();
	   q != p->moves.end(); q++)
      {
	// 初手だけ
	if (q->getMove() == moves[0])
	{
	  categories.push_back(std::pair<int, std::string>(q->getLogProb(),
							   p->category));
	  break;
	}
      }
    }
    std::sort(categories.begin(), categories.end());
    std::string filename(argv[i]);
    if (filename.rfind("/") != std::string::npos)
    {
      filename = filename.substr(filename.rfind("/") + 1);
    }
    // 一番高いのだけ出力
    if (categories.size() > 0)
    {
      std::cout << filename << " "
		<< categories[0].first << " "
		<< categories[0].second << std::endl;
    }
    else
    {
      std::cout << filename << " Not found" << std::endl;
    }
  }

  return 0;
}
