/* indexList.h
 */
#ifndef _INDEXLIST_H
#define _INDEXLIST_H

#include "osl/misc/fixedCapacityVector.h"
namespace osl
{
  namespace ppair
  {
    struct IndexList : public FixedCapacityVector<unsigned int, 80>
    {
    };
  }
}

#endif /* _INDEXLIST_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
