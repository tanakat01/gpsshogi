#ifndef SEARCH_H
#define SEARCH_H

#include "osl/game_playing/searchPlayer.h"

namespace osl
{
  namespace game_playing
  {
    class GameState;
  }
  namespace gpsshell
  {
    class SearchThread
    {
    public:
      SearchThread(osl::game_playing::SearchPlayer& player,
                   const osl::game_playing::GameState& gameState, const int time)
        : player(player), gameState(gameState), time(time) {
        }
      void operator()() {
        player.searchWithSecondsForThisMove(gameState, time);
      }
    private:
      osl::game_playing::SearchPlayer& player;
      const osl::game_playing::GameState& gameState;
      const int time;
    public:
      static const int DEFAULT_NODE_DEPTH_LIMIT = 1200;
      static const int DEFAULT_NODE_INITIAL_DEPTH_LIMIT = 400;
      static const int DEFAULT_NODE_DEEPNING_STEP = 200;
      static const int DEFAULT_NODE_LIMIT = 1600000;

      static const int DEFAULT_TABLE_SIZE_LIMIT = 5000000;
      static const int DEFAULT_TABLE_RECORD_LIMIT = -5;
      // static const int DEFAULT_CHECKMATE_NODE_LIMIT = CHECKMATE_DEFAULT_TOTAL_NODE_LIMIT;
      static const int DEFAULT_TIME = 120;
    };
  }
}

#endif /* SEARCH_H */

// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
