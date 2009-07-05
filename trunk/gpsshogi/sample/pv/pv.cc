#include <tcutil.h>
#include <tchdb.h>

#include "osl/record/compactBoard.h"
#include "osl/apply_move/applyMove.h"
#include "osl/state/numEffectState.h"
#include "osl/search/alphaBeta2.h"
#include "osl/search/moveWithComment.h"
#include "osl/search/simpleHashTable.h"
#include "osl/stl/vector.h"
#include "osl/record/csaRecord.h"
#include <boost/program_options.hpp>
#include <iostream>
#include <sstream>

namespace po = boost::program_options;
using namespace osl;

static void intToString(unsigned int x, std::string &str)
{
  for (int i = 0; i < 4; ++i)
  {
    str += static_cast<char>((x >> (8 * i)) & 255);
  }
}

int main(int argc, char **argv)
{
  int limit;

  boost::program_options::options_description command_line_options;
  command_line_options.add_options()
    ("search-limit,l",
     po::value<int>(&limit)->default_value(1200),
     "maximum limit of search")
    ("input-file", po::value<std::vector<std::string> >(),
     "input CSA files")
    ;

  po::positional_options_description p;
  p.add("input-file", -1);

  std::vector<std::string> files;
  po::variables_map vm;
  try
  {
    po::store(po::command_line_parser(argc, argv).
	      options(command_line_options).positional(p).run(),
	      vm);
    po::notify(vm);
    files = vm["input-file"].as<std::vector<std::string> >();
  }
  catch (std::exception& e)
  {
    std::cerr << "error in parsing options" << std::endl
	      << e.what() << std::endl;
    std::cerr << command_line_options << std::endl;
    return 1;
  }

  if (!eval::ml::TestEval::setUp())
  {
    std::cerr << "Failed to load eval data" << std::endl;
    return 1;
  }
  if (!progress::ml::TestProgress::setUp())
  {
    std::cerr << "Failed to load progress data" << std::endl;
    return 1;
  }

  TCHDB *hdb;
  hdb = tchdbnew();

  if (!tchdbopen(hdb, "pvs.tch", HDBOWRITER | HDBOCREAT))
  {
    int ecode = tchdbecode(hdb);
    std::cerr << "open error: " << tchdberrmsg(ecode) << std::endl;
    return 1;
  }

  try
  {
    for (size_t i = 0; i < files.size(); ++i)
    {
      CsaFile file(files[i]);
      NumEffectState state = file.getInitialState();
      // only use initial state, no moves
      search::SearchState2::checkmate_t checker;
      osl::CountRecorder recorder;

      SimpleHashTable table(std::numeric_limits<size_t>::max(), 200);
      table.setVerbose(2); // debug
      AlphaBeta2TestEval searcher(state, checker, &table, recorder);

      MoveWithComment pv;
      const Move best_move = searcher.computeBestMoveIteratively(
	limit, 200, 400,
	std::numeric_limits<size_t>::max(),
	search::TimeAssigned(MilliSeconds::Interval(120*120)),
	&pv);
      std::string value;
      value.reserve((pv.moves.size() + 1) * 4);
      intToString(best_move.intValue(), value);
      for (size_t j = 0; j < pv.moves.size(); ++j)
      {
	intToString(pv.moves[j].intValue(), value);
      }
      record::CompactBoard board(state);
      std::ostringstream oss(std::ostringstream::out);
      oss << board;
      const std::string &key = oss.str();
      if (!tchdbput(hdb, key.data(), key.length(),
		    value.data(), value.length()))
      {
	std::cerr << "failed to write " << state << best_move << std::endl;
      }
    }
  }
  catch (...)
  {
    if (!tchdbclose(hdb))
    {
      int ecode = tchdbecode(hdb);
      std::cerr << "close error: " << tchdberrmsg(ecode) << std::endl;
    }
    throw;
  }

  if (!tchdbclose(hdb))
  {
    int ecode = tchdbecode(hdb);
    std::cerr << "close error: " << tchdberrmsg(ecode) << std::endl;
  }

  tchdbdel(hdb);
  return 0;
}
