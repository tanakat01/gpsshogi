/* indexList.h
 */
#ifndef _INDEXLIST_H
#define _INDEXLIST_H

#include <ext/slist>

namespace osl
{
  namespace ppair
  {
    struct IndexList : public __gnu_cxx::slist<int>
    {
    };
  }
}

#endif /* _INDEXLIST_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
