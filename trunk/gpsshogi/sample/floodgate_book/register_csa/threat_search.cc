#include "threat_search.h"
#include <osl/annotate/analysesResult.h>
#include <osl/annotate/analyzer.h>
#include <osl/csa.h>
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

std::vector<int> rc::
ThreatSearch::search(const std::vector<osl::Move>& moves)
{
  std::vector<int> ret;

  osl::NumEffectState state;
  osl::annotate::ThreatmateAnalyzer analyzer;
  osl::annotate::AnalysesResult prev_result;
  for (int i=0; i<moves.size(); ++i) {
    const osl::Move move = moves[i];
    if (!(move.isNormal() && state.isValidMove(move))) {
      break;
    }

    state.makeMove(move);
    if (i < ignore_initial_moves) {
      continue;
    }

    { // checkmate
      osl::annotate::AnalysesResult result;
      osl::annotate::CheckmateWin analyzer;
      analyzer.match(result, state, moves /* dummy */, 0 /* dummy */ );
      if (result.checkmate_win == osl::annotate::True) {
        break;
      }
    }

    osl::annotate::AnalysesResult current_result;
    analyzer.match(current_result, state, moves, i);
    if (current_result.threatmate != osl::annotate::True) {
      prev_result = osl::annotate::AnalysesResult();
      continue;
    }

    if (prev_result.threatmate == osl::annotate::True) {
      if (move.to() != moves[i-1].to()) {
        // Found!!!
        ret.push_back(i+1);
      }
    }
    prev_result = current_result;
  }

  return ret;
}

