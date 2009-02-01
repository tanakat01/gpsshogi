#include "book.h"
#include "osl/record/kanjiPrint.h"
#include "osl/record/csa.h"
#include <gsl_cdf.h>
#include <boost/shared_ptr.hpp>
#include <boost/format.hpp>
#include <boost/lambda/lambda.hpp>
#include <boost/lambda/bind.hpp>
#include <cmath>
#include <iostream>

using namespace boost::lambda;

int osl::gpsshell::
Book::getStateIndex(const osl::SimpleState& state, 
                    const osl::vector<osl::Move>& moves) const
{
  int state_index = the_book->getStateIndex(moves);
  if (state_index < 0)
    state_index = the_book->getStateIndex(state); // it could take a long time
  return state_index;
}

void osl::gpsshell::
Book::showState(const osl::SimpleState& state, 
                const osl::vector<osl::Move>& moves,
                int max_count) const
{
  osl::record::KanjiPrint printer(std::cerr, 
                                  boost::shared_ptr<osl::record::Characters>(
                                            new osl::record::KIFCharacters())
                                  );

  const int state_index = getStateIndex(state, moves);
  if (state_index < 0)
  {
    std::cout << "The current position not found in the book" << std::endl;
    return;
  }

  const Player turn = state.getTurn();
  const int black_win = the_book->getBlackWinCount(state_index);
  const int white_win = the_book->getWhiteWinCount(state_index);
  const int trial     = black_win + white_win;
  double win_rate = 0.0;
  double standard_deviation = 0.0;
  double cd = 0.0; // cumulative distribution
  if (trial > 0)
  {
    if (turn == osl::BLACK)
    {
      win_rate = 1.0 * black_win / trial;
      //cd = gsl_cdf_binomial_Q(1, 0.5, 2); // 0.25
      //cd = gsl_cdf_binomial_P(1, 0.5, 2); // 0.75
      cd = gsl_cdf_binomial_P(black_win, 0.5, trial);
    }
    else
    {
      win_rate = 1.0 * white_win / trial;
      cd = gsl_cdf_binomial_P(white_win, 0.5, trial);
    }
    standard_deviation = sqrt( win_rate * (1-win_rate) / trial);
  }

  std::cout << boost::format("State_index: % 7d\n")   % state_index
            << boost::format("Black win:   % 7d\n")   % black_win
            << boost::format("White win:   % 7d\n")   % white_win
            <<               "Binomial:\n" 
            << boost::format("  E(X) [win rate] : % 7.4f\n") % win_rate
            << boost::format("  D(X):             % 7.4f\n") % standard_deviation
            << boost::format("  cumulative:       % 7.4f\n") % cd;

  std::cout << "\n";
  printer.print(state);
  std::cout << "\n";

  osl::gpsshell::WMoveContainer wmoves = the_book->getMoves(state_index);
  std::cout << boost::format("found %d moves\n") % wmoves.size();
  std::sort(wmoves.begin(), wmoves.end(), osl::record::opening::WMoveSort());
  for (osl::gpsshell::WMoveContainer::const_iterator each = wmoves.begin();
       each != wmoves.end(); ++each)
  {
    if (--max_count < 0) break;
    std::cout << boost::format("[% 6d] %s\n") % each->getWeight() 
                                              % osl::record::csa::show(each->getMove());
    // const int next_index = each->getStateIndex();
    //printer.print(the_book->getBoard(next_index));
  }
}

osl::gpsshell::WMoveContainer osl::gpsshell::
Book::getMoves(const osl::SimpleState& state, 
               const osl::vector<osl::Move>& moves) const
{
  const int state_index = getStateIndex(state, moves);
  if (state_index < 0)
  {
    return WMoveContainer(); // empty
  }

  WMoveContainer wmoves = the_book->getMoves(state_index);
  std::sort(wmoves.begin(), wmoves.end(), osl::record::opening::WMoveSort());
  return wmoves;
}

// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
