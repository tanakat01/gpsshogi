#ifndef _UTIL_H
#define _UTIL_H
#include "osl/ptype.h"
#include "osl/move.h"
#include <qstring.h>

class Util
{
public:
  static QString getKanjiPiece(osl::Ptype p);
  static QString moveToString(osl::Move m);
};

#endif // _UTIL_H
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
