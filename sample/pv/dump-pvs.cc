#include <tcutil.h>
#include <tchdb.h>
#include "moves.pb.h"
#include "osl/record/compactBoard.h"
#include "osl/apply_move/applyMove.h"
#include "osl/state/numEffectState.h"
#include "osl/record/csaRecord.h"

#include <iostream>
#include <sstream>
#include <boost/program_options.hpp>

namespace po = boost::program_options;
using namespace osl;

static void valueToMoves(std::string str, std::vector<Move> &moves)
{
  Moves pv_moves;
  if (pv_moves.ParseFromString(str))
  {
    for (int i = 0; i < pv_moves.moves_size(); ++i)
    {
      moves.push_back(Move::makeDirect(pv_moves.moves(i)));
    }
  }
}

int main(int argc, char **argv)
{
  bool validate;
  boost::program_options::options_description command_line_options;
  command_line_options.add_options()
    ("validate",
     po::value<bool>(&validate)->default_value(false),
     "validate PV file")
    ;

  po::variables_map vm;
  try
  {
    po::store(po::parse_command_line(argc, argv, command_line_options),
	      vm);
    po::notify(vm);
  }
  catch (std::exception& e)
  {
    std::cerr << "error in parsing options" << std::endl
	      << e.what() << std::endl;
    std::cerr << command_line_options << std::endl;
    return 1;
  }

  TCHDB *hdb;
  hdb = tchdbnew();

  if (!tchdbopen(hdb, "pvs.tch", HDBOREADER))
  {
    int ecode = tchdbecode(hdb);
    std::cerr << "open error: " << tchdberrmsg(ecode) << std::endl;
    return 1;
  }

  try
  {
    tchdbiterinit(hdb);
    char *key;
    int key_len;
    while ((key = static_cast<char *>(tchdbiternext(hdb, &key_len))) != NULL)
    {
      int value_len;
      char *value =
	static_cast<char *>(tchdbget(hdb, key, key_len, &value_len));
      if (value)
      {
	record::CompactBoard board;
	std::string k(key, key_len);
	std::istringstream iss(k);
	iss >> board;
	SimpleState state = board.getState();
	std::string v(value, value_len);
	std::vector<Move> moves;
	valueToMoves(v, moves);
	free(value);
	if (!validate)
	{
	  std::cout << state;
	  for (size_t i = 0; i < moves.size(); ++i)
	  {
	    std::cout << record::csa::show(moves[i]) << " ";
	  }
	  std::cout << std::endl;
	}
	else
	{
	  SimpleState new_state(state);
	  for (size_t i = 0; i < moves.size(); ++i)
	  {
	    if (moves[i].isPass())
	    {
	      new_state.changeTurn();
	      continue;
	    }
	    else if (!new_state.isValidMove(moves[i]))
	    {
	      std::cout << "Invalid move" << moves[i] << std::endl
			<< new_state << std::endl;
	      break;
	    }
	    apply_move::ApplyMoveOfTurn::doMove(new_state, moves[i]);
	  }
	}
      }
      free(key);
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
