/* discriminationInstance.h
 */
#ifndef _STAT_DISCRIMINATIONINSTANCE_H
#define _STAT_DISCRIMINATIONINSTANCE_H

#include <iostream>
#include <cstddef>
#include <cassert>
namespace osl
{
  namespace stat
  {
    template<int max_elements>
    struct DiscriminationInstance
    {
      enum { MAX_ELEMENTS = max_elements };
      unsigned int indices[MAX_ELEMENTS];
      bool values[MAX_ELEMENTS];		// true: +1, false: -1
      unsigned char size;
      DiscriminationInstance() : size(0)
      {
      }
      void add(size_t index, bool added)
      {
	assert(size < MAX_ELEMENTS);
	indices[size] = index;
	values[size] = added;
	++size;
      }
      void clear() { size = 0; }
    };

    template<int max_elements>
    std::ostream& operator<<(std::ostream& os, 
			     const DiscriminationInstance<max_elements>& e)
    {
      for (size_t i=0; i<e.size; ++i)
	os << e.indices[i] << " " << e.values[i] << "  ";
      return os;
    }
  } // namespace stat
} // namespace osl

#endif /* _STAT_DISCRIMINATIONINSTANCE_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
