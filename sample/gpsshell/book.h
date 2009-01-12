#ifndef _GPS_GPSSHELL_BOOK_H
#define _GPS_GPSSHELL_BOOK_H

#include "osl/state/simpleState.h"
#include "osl/record/opening/openingBook.h"
#include <boost/scoped_ptr.hpp>
#include <string>

namespace osl
{
  namespace gpsshell
  {
    class Book
    {
      boost::scoped_ptr<osl::record::opening::WeightedBook> the_book;
    public:
      Book(const std::string& filename)
      {
        the_book.reset(new osl::record::opening::WeightedBook(filename.c_str()));
      }

      /**
       * Show a state in the book.
       *
       * @param state a state to show
       * @param moves moves from the initial state to the state.
       * @param max_count a max count of showing wmoves from the state to
       *        next states. 
       */
      void showState(const osl::SimpleState& state, 
                     const osl::vector<osl::Move>& moves,
                     int max_count) const;
    };
  }
}

#endif /* _GPS_GPSSHELL_BOOK_H */

// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
