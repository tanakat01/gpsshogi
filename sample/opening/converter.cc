// Convert from DBM to WeightedBook format

#include <stdexcept>
#include <sstream>
#include "osl/record/record.h"
#include "osl/record/compactBoard.h"
#include "osl/apply_move/applyMove.h"
#include "editor.h"

void convertToOpening(const char *db_name, const char *opening_name)
{
  DBM *db = dbm_open(const_cast<char *>(db_name), O_RDONLY, 00644);
  DBM *tmp_db = dbm_open("tmp_opening_status", O_RDWR | O_CREAT | O_TRUNC, 00644);
  if (!db || !tmp_db)
    throw std::runtime_error("Failed to open DBM");
  osl::vector<std::string> boards;

  osl::SimpleState hirateState(osl::HIRATE);
  osl::record::CompactBoard hirateBoard(hirateState);
  std::ostringstream oss(std::ostringstream::out);
  oss << hirateBoard;

  int start_index = 0;
  int n_states = 0;
  int n_moves = 0;
  datum key = dbm_firstkey(db);

  // Record index nubmers
  while (key.dptr != NULL)
  {
    datum val = dbm_fetch(db, key);
    assert(key.dptr != NULL);

    datum record;
    std::ostringstream oss_val(std::ostringstream::out);
    osl::record::writeInt(oss_val, n_states);
    const std::string& val_string = oss_val.str();
    record.dptr = malloc(sizeof(char) * val_string.length());
    memcpy(record.dptr, val_string.data(), val_string.length());
    record.dsize = val_string.length();
    if (dbm_store(tmp_db, key, record, DBM_REPLACE) != 0)
      throw std::runtime_error("Failed to Write status");

    std::string key_string((char *)key.dptr, key.dsize);
    boards.push_back(key_string);

    std::string str((char *)val.dptr, val.dsize);
    std::istringstream iss(str);
    State state;
    iss >> state;

    n_states++;
    n_moves += state.getMoves().size();

    key = dbm_nextkey(db);
  }

  std::ofstream ofs(opening_name);
  osl::record::writeInt(ofs, 1);		// version number
  osl::record::writeInt(ofs, n_states);
  osl::record::writeInt(ofs, n_moves);
  osl::record::writeInt(ofs, start_index);

  n_moves = 0;
  // Write states
  for (unsigned int i = 0; i < boards.size(); i++)
  {
    datum key;
    key.dptr = malloc(sizeof(char) * boards[i].length());
    memcpy(key.dptr, boards[i].data(), boards[i].length());
    key.dsize = boards[i].length();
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

    key = dbm_nextkey(db);
  }

  // Write moves
  for (unsigned int i = 0; i < boards.size(); i++)
  {
    datum key;
    key.dptr = malloc(sizeof(char) * boards[i].length());
    memcpy(key.dptr, boards[i].data(), boards[i].length());
    key.dsize = boards[i].length();
    datum val = dbm_fetch(db, key);

    std::string str((char *)val.dptr, val.dsize);
    std::istringstream iss(str);
    State state;
    iss >> state;

    osl::vector<osl::record::opening::WMove> moves = state.getMoves();
    for (unsigned int i = 0; i < moves.size(); i++)
    {
      osl::SimpleState newState(state.getState());
      osl::ApplyMoveOfTurn::doMove(newState, moves[i].getMove());
      osl::record::CompactBoard board(newState);
      std::ostringstream oss(std::ostringstream::out);
      oss << board;

      datum key;
      const std::string& key_string = oss.str();
      key.dptr = malloc(sizeof(char) * key_string.length());
      memcpy(key.dptr, key_string.data(), key_string.length());
      key.dsize = key_string.length();

      datum val = dbm_fetch(tmp_db, key);
      if (val.dptr == NULL)
	throw std::runtime_error("Failed to get status");
      std::string str((char *)val.dptr, val.dsize);
      std::istringstream iss(str);
  
      osl::record::opening::WMove wmove(moves[i].getMove(),
					osl::record::readInt(iss),
					moves[i].getWeight());
      ofs << wmove;
    }
  }

  // Write compactBoard
  for (unsigned int i = 0; i < boards.size(); i++)
  {
    ofs.write(boards[i].data(), boards[i].length());
  }

  dbm_close(db);
}
