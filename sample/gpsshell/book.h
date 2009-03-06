#ifndef _GPS_GPSSHELL_BOOK_H
#define _GPS_GPSSHELL_BOOK_H

#include "osl/state/simpleState.h"
#include "osl/record/opening/openingBook.h"
#include <boost/shared_ptr.hpp>
#include <string>

namespace osl
{
  namespace gpsshell
  {
    typedef std::vector<osl::record::opening::WMove> WMoveContainer;
    
    class Book
    {
      boost::shared_ptr<osl::record::opening::WeightedBook> the_book;
    public:
      Book(const std::string& filename)
      {
        the_book.reset(new osl::record::opening::WeightedBook(filename.c_str()));
      }
      /**
       * Find a state index for a state. The moves from the initial position
       * to the state could reduce the time to find out.
       *
       * @param state a target state
       * @param moves moves from the initial position to the state.
       * @return state index; if it is not found, return -1.
       */
      int getStateIndex(const osl::SimpleState& state, 
                        const osl::vector<osl::Move>& moves) const;
      /**
       * Show a state in the book.
       *
       * @param state a state to show
       * @param moves moves from the initial state to the state
       * @param max_count a max count of showing wmoves from the state to
       *        next states. 
       */
      void showState(const osl::SimpleState& state, 
                     const osl::vector<osl::Move>& moves,
                     int max_count) const;
      /**
       * Return wmoves in the book from a state. The wmoves are sorted by a
       * weight (desc).
       *
       * @param state a target state
       * @param moves moves from the initial position to the state
       */
      WMoveContainer getMoves(const osl::SimpleState& state, 
                              const osl::vector<osl::Move>& moves) const;
      /**
       * Return a WeightedBook object.
       */
      const boost::shared_ptr<osl::record::opening::WeightedBook> getWeightedBook() const
      {
        return the_book;
      }
    };
  }
}

#endif /* _GPS_GPSSHELL_BOOK_H */

// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
