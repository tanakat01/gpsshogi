/* indexList.h
 */
#ifndef _INDEXLIST_H
#define _INDEXLIST_H

#include <ext/slist>
namespace osl
{
  namespace ppair
  {
    struct IndexList : public __gnu_cxx::slist<unsigned int>
    {
      typedef __gnu_cxx::slist<unsigned int> base_t;
    };
  }
}

#endif /* _INDEXLIST_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
