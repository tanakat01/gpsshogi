// Convert from DBM to WeightedBook format

#include <stdexcept>
#include <sstream>
#include <map>
#include "osl/record/record.h"
#include "osl/record/compactBoard.h"
#include "osl/apply_move/applyMove.h"
#include "editor.h"

void convertToOpening(const char *db_name, const char *opening_name)
{
  DBM *db = dbm_open(const_cast<char *>(db_name), O_RDONLY, 00644);
  if (!db)
    throw std::runtime_error("Failed to open DBM");
  std::map<std::string, int> indices;

  int n_moves = 0;
  datum key = dbm_firstkey(db);

  // Record index nubmers
  while (key.dptr != NULL)
  {
    datum val = dbm_fetch(db, key);
    assert(key.dptr != NULL);

    std::string key_string((char *)key.dptr, key.dsize);
    indices[key_string] = 0;

    std::string str((char *)val.dptr, val.dsize);
    std::istringstream iss(str);
    State state;
    iss >> state;

    n_moves += state.getMoves().size();

    key = dbm_nextkey(db);
  }

  int n_states = 0;
  for (std::map<std::string, int>::iterator it = indices.begin();
       it != indices.end(); it++)
  {
    it->second = n_states++;
  }

  int start_index;
  {
    osl::SimpleState hirateState(osl::HIRATE);
    osl::record::CompactBoard hirateBoard(hirateState);
    std::ostringstream oss(std::ostringstream::out);
    oss << hirateBoard;
    const std::string& key_string = oss.str();

    start_index = indices[key_string];
  }

  std::ofstream ofs(opening_name);
  osl::record::writeInt(ofs, 1);		// version number
  osl::record::writeInt(ofs, n_states);
  osl::record::writeInt(ofs, n_moves);
  osl::record::writeInt(ofs, start_index);

  n_moves = 0;
  // Write states
  for (std::map<std::string, int>::const_iterator it = indices.begin();
       it != indices.end(); it++)
  {
    datum key;
    key.dptr = (void *)it->first.data();
    key.dsize = it->first.length();
    datum val = dbm_fetch(db, key);
    assert(val.dptr != NULL);

    std::string str((char *)val.dptr, val.dsize);
    std::istringstream iss(str);
    State state;
    iss >> state;

    int moves = state.getMoves().size();
    osl::record::writeInt(ofs, n_moves);
    osl::record::writeInt(ofs, moves);
    osl::record::writeInt(ofs, state.getBlackWinCount());
    osl::record::writeInt(ofs, state.getWhiteWinCount());

    n_moves += moves;
  }

  // Write moves
  for (std::map<std::string, int>::const_iterator it = indices.begin();
       it != indices.end(); it++)
  {
    State state;
    {
      datum key;
      key.dptr = (void *)it->first.data();
      key.dsize = it->first.length();
      datum val = dbm_fetch(db, key);

      std::string str((char *)val.dptr, val.dsize);
      std::istringstream iss(str);
      iss >> state;
    }

    osl::vector<osl::record::opening::WMove> moves = state.getMoves();
    for (unsigned int i = 0; i < moves.size(); i++)
    {
      osl::SimpleState newState(state.getState());
      osl::ApplyMoveOfTurn::doMove(newState, moves[i].getMove());
      osl::record::CompactBoard board(newState);
      std::ostringstream oss(std::ostringstream::out);
      oss << board;

      const std::string& key_string = oss.str();
      int nextIndex = -1; 

      std::map<std::string, int>::iterator it = indices.find(key_string);
      if (it != indices.end())
      {
	nextIndex = it->second;
      }
  
      osl::record::opening::WMove wmove(moves[i].getMove(),
					nextIndex,
					moves[i].getWeight());
      ofs << wmove;
    }
  }

  // Write compactBoard
  for (std::map<std::string, int>::const_iterator it = indices.begin();
       it != indices.end(); it++)
  {
    ofs.write(it->first.data(), it->first.length());
  }

  dbm_close(db);
}
