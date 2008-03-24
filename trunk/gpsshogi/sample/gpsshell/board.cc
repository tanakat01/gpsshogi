#include "board.h"
#include "osl/state/numEffectState.h"
#include "osl/apply_move/applyMove.h"
#include "osl/eval/progressEval.h"
#include "osl/progress/effect5x3.h"
#include "osl/threatmate/richPredictor.h"
#include <iostream>

osl::gpsshell::
Board::Board()
  : initial((SimpleState(HIRATE))),
    black_color(osl::record::Color::NONE),
    white_color(osl::record::Color::NONE),
    last_color(osl::record::Color::NONE)
{
}

osl::gpsshell::
Board::~Board()
{
}

bool osl::gpsshell::
Board::next()
{
  if (current_move >= moves.size())
  {
    std::cout << "false" << std::endl;
    return false;
  }
  else
  {
    current_move++;
    return true;
  }
}

bool osl::gpsshell::
Board::prev()
{
  if (current_move <= 0)
  {
    return false;
  }
  else
  {
    current_move--;
    return true;
  }
}

void osl::gpsshell::
Board::first()
{
  while(prev())
  {}
}

void osl::gpsshell::
Board::last()
{
  while(next())
  {}
}

void osl::gpsshell::
Board::move(const osl::Move move)
{
  assert(current_move == moves.size());
  moves.push_back(move);
  next();
  return;
}

void osl::gpsshell::
Board::shrink()
{
  osl::vector<osl::Move> new_moves;
  for (size_t i=0; i<current_move; i++)
  {
    new_moves.push_back(moves[i]);
  }
  moves = new_moves;
}

osl::NumEffectState osl::gpsshell::
Board::getState() const
{
  NumEffectState state = initial;
  // TODO Ask Kaneko osl::NumEffectState state(osl::state::SimpleState(HIRATE)); // no function error
  for (size_t i=0; i < current_move; i++)
  {
     osl::Move move = moves[i];
     ApplyMoveOfTurn::doMove(state, move);
  }
  return state;
}

void osl::gpsshell::
Board::showState() const
{
  osl::NumEffectState state = getState();
  const osl::Move move = getCurrentMove();
  const boost::shared_ptr<osl::record::KIFCharacters> characters(new osl::record::KIFCharacters());
  osl::record::KanjiPrint printer(std::cout, characters);
  printer.setBlackColor(black_color);
  printer.setWhiteColor(white_color);
  printer.setLastMoveColor(last_color);
  printer.print(state, &move);
}

void osl::gpsshell::
Board::showEval() const
{
  osl::NumEffectState state = getState();
  osl::eval::ProgressEval eval(state);
  std::cout << "É¾²ÁÃÍ: "
            << eval.value() << " ("
            << eval.openingValue()*16 << " "
            << eval.endgameValue()*16 << " "
            << eval.attackDefenseBonus() << " "
            << eval.minorPieceValue() << ")"
            << std::endl;
  osl::progress::Effect5x3 progress(state);
  std::cout << "¿Ê¹ÔÅÙ: "
            << progress.progress16().value() << " "
            << progress.progress16(osl::BLACK).value() << " "
            << progress.progress16(osl::WHITE).value() << " "
            << std::endl;
  if (current_move > 0 && current_move-1 < moves.size()) {
    osl::threatmate::RichPredictor predictor;
    std::cout << "µÍ¤á¤í³ÎÎ¨: "
	      << predictor.predict(state, moves[current_move-1])
	      << std::endl;
  }
}

// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
