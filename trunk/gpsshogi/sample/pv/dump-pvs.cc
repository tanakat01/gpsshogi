#include <tcutil.h>
#include <tchdb.h>
#include "osl/record/compactBoard.h"
#include "osl/state/numEffectState.h"
#include "osl/record/csaRecord.h"

#include <iostream>
#include <sstream>

using namespace osl;

static void valueToMoves(std::string str, std::vector<Move> &moves)
{
  for (size_t i = 0; i < str.length() / 4; ++i)
  {
    int value = 0;
    for (int j = 0; j < 4; ++j)
    {
      value += ((static_cast<int>(str[i * 4 + j]) & 255) << (j * 8));
    }
    moves.push_back(Move::makeDirect(value));
  }
}

int main(int argc, char **argv)
{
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
	std::cout << board.getState();
	std::string v(value, value_len);
	std::vector<Move> moves;
	valueToMoves(v, moves);
	for (size_t i = 0; i < moves.size(); ++i)
	{
	  std::cout << record::csa::show(moves[i]) << " ";
	}
	std::cout << std::endl;
	free(value);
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
