#ifndef _REGIST_CSA_TABLES_H
#define _REGIST_CSA_TABLES_H

#include <boost/optional.hpp>
#include <string>

struct Game
{
  std::string game_name;
  uint32_t game_id;
  std::string timestamp;
  std::string kifu;

  Game(const std::string& _game_name,
       uint32_t _game_id,
       const std::string& _timestamp,
       const std::string& _kifu = "")
    : game_name(_game_name), game_id(_game_id), timestamp(_timestamp), kifu(_kifu)
  {}
};

struct Moves
{
  uint32_t game_id;
  uint32_t nth;         // stats with 1
  std::string move;
  uint64_t position_id;
  uint32_t think_time;
  std::string comment;

  Moves(uint32_t _game_id,
        uint32_t _nth,
        const std::string& _move,
        uint64_t _position_id,
        uint32_t _think_time = 0,
        const std::string& _comment = "")
    : game_id(_game_id), nth(_nth), move(_move), position_id(_position_id),
      think_time(_think_time), comment(_comment)
  {}
};

struct NewMoves
{
  uint32_t game_id;
  uint32_t nth;
};

uint64_t selectLastAutoIncrementId();
boost::optional<uint32_t> selectGameId(const std::string& game_name);
boost::optional<Game> selectGameById(const uint32_t game_id);
Game addGame(const std::string& csa_file);
boost::optional<uint64_t> selectPositionId(const std::string& sfen);
uint64_t addPosition(const std::string& sfen);
boost::optional<Moves> selectMoves(const uint32_t game_id, const uint32_t nth);
/**
 * Returns true if an insertion takes place; otherwise, false.
 */
bool addMoves(const Moves& moves);

uint32_t countGames(const Game& game, uint64_t position_id);
/**
 * Add a new entry in the NEW_MOVES table.
 *
 * nth: n-th move, starting with 1.
 */
bool addNewMoves(uint32_t game_id, uint32_t nth);

bool pickUpNewMoves(NewMoves& new_moves);

#endif /* _REGIST_CSA_TABLES_H */
