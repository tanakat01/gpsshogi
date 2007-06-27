/* kanjiPrint.h
 */
#ifndef RECORD_KANJIPRINTCOLOR_H
#define RECORD_KANJIPRINTCOLOR_H

#include "osl/state/simpleState.h"
#include <iosfwd>
namespace osl
{
  class Move;

  namespace gpsshell
  {
    /**
     * 局面を漢字でカラーで表示する.
     */
    class KanjiPrintColor
    {
      std::ostream& os;
    public:
      explicit KanjiPrintColor(std::ostream& os);
      ~KanjiPrintColor();
    
      void print(const SimpleState& state, const osl::Move& move);
      static const char* kanji(PtypeO);
    };
    

  } // namespace record
} // NAMESPACE OSL


#endif /* RECORD_KANJIPRINTCOLOR_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
