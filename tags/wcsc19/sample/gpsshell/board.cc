#include "board.h"
#include "osl/state/numEffectState.h"
#include "osl/apply_move/applyMove.h"
#include "osl/eval/progressEval.h"
#include "osl/eval/experimental/testEval.h"
#include "osl/progress/effect5x3.h"
#include "osl/record/csa.h"
#include "osl/threatmate/richPredictor.h"
#include <iostream>

osl::gpsshell::
Board::Board()
  : initial((SimpleState(HIRATE))),
    current_move(0),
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
Board::next(size_t n)
{
  while (n--)
  {
    if (current_move >= moves.size())
    {
      std::cout << "false" << std::endl;
      return false;
    }
    else
      current_move++;
  }
  return true;
}

bool osl::gpsshell::
Board::prev(size_t n)
{
  while (n--)
  {
    if (current_move <= 0)
    {
      return false;
    }
    else
      current_move--;
  }
  return true;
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
  moves.resize(current_move);
  time.resize(current_move);
  search_info.resize(current_move);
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
Board::showHistory() const
{
  for (size_t i=0; i<current_move; ++i) {
    std::cout << " " << record::csa::show(moves[i]);
  }
  std::cout << std::endl;
}

void osl::gpsshell::
Board::showState() const
{
  const osl::NumEffectState state = getState();
  const osl::Move move = getCurrentMove();
  const boost::shared_ptr<osl::record::KIFCharacters> characters(new osl::record::KIFCharacters());
  osl::record::KanjiPrint printer(std::cout, characters);
  printer.setBlackColor(black_color);
  printer.setWhiteColor(white_color);
  printer.setLastMoveColor(last_color);
  printer.print(state, &move);

  if (move.isNormal())
    std::cout << osl::record::csa::show(move) << std::endl;
  if (current_move > 0) {
    const size_t id = current_move-1;
    if (id < time.size())
      std::cout << "T " << time[id] << std::endl;
    if (id < search_info.size()) {
      std::cout << "eval " << search_info[id].value;
      for (size_t i=0; i<search_info[id].moves.size(); ++i) {
	std::cout << ' ' << osl::record::csa::show(search_info[id].moves[i]);
      }
      std::cout << std::endl;
    }
  }
}

void osl::gpsshell::
Board::showEval(const std::string& name) const
{
  osl::NumEffectState state = getState();
  if (name == "test") 
  {
    osl::progress::experimental::TestProgress progress(state);
    osl::eval::experimental::TestEval eval(state);
    std::cout << "É¾²ÁÃÍ: "
	      << eval.value() << " ("
	      << eval.openingValue()*progress.maxProgress() << " "
	      << eval.midgameValue()*progress.maxProgress() << " "
	      << eval.endgameValue()*progress.maxProgress() << ")"
	      << std::endl;
    std::cout << "¿Ê¹ÔÅÙ: "
	      << progress.progress() << " / "
	      << progress.maxProgress() << " "
	      << progress.progress16().value() << " "
	      << progress.progress16(osl::BLACK).value() << " "
	      << progress.progress16(osl::WHITE).value() << " "
	      << std::endl;    
  }
  else 
  {
    if (name != "progress")
      std::cerr << name << " is not supported. use progress instead\n";    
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
  }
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
