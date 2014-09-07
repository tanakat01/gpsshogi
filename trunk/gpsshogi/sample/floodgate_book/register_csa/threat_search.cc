#include "threat_search.h"
#include <osl/csa.h>
#include <osl/checkmate/dualDfpn.h>
#include <osl/numEffectState.h>
#include <osl/oslConfig.h>
#include <iostream>

rc::
ThreatSearch::ThreatSearch(int ignore_initial_moves_)
  : ignore_initial_moves(ignore_initial_moves_)
{ }

void rc::
ThreatSearch::setup()
{
  osl::OslConfig::setUp();
}

bool rc::
ThreatSearch::isCheckmate(const osl::NumEffectState& state) const
{
  osl::DualDfpn checkmate;
  osl::Move dummy;
  osl::HashKey key(state);
  osl::PathEncoding pe(state.turn());
  const bool win = checkmate.isWinningState(LIMIT, state, key, pe, dummy);
  return win;
}

int rc::
ThreatSearch::isThreatmate(const osl::NumEffectState& _state) const
{
  osl::DualDfpn checkmate;
  osl::NumEffectState state(_state);
  state.changeTurn();
  osl::Move dummy;
  osl::HashKey key(state);
  osl::PathEncoding pe(state.turn());
  const bool win = checkmate.isWinningState(LIMIT, state, key, pe, dummy);
  if (win) {
    return checkmate.totalNodeCount();
  } else {
    return 0;
  }
}

std::vector<int> rc::
ThreatSearch::search(const std::vector<osl::Move>& moves)
{
  std::vector<int> ret;

  osl::NumEffectState state;
  bool prev_result = false;
  for (int i=0; i<moves.size(); ++i) {
    const osl::Move move = moves[i];
    if (!(move.isNormal() && state.isValidMove(move))) {
      break;
    }

    state.makeMove(move);
    if (i < ignore_initial_moves) {
      continue;
    }

    if (state.inCheck()) {
      prev_result = false;
      continue;
    }

    if (isCheckmate(state)) {
      break;
    }

    const int node_count = isThreatmate(state);
    // Easy threatmantes are not counted in.
    const bool current_result = node_count > 100;

    if (current_result && prev_result &&
        move.to() != moves[i-1].to()) {
      // Found!!!
      ret.push_back(i+1);
    }

    prev_result = current_result;
  } // for move

  return ret;
}

