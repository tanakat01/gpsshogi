/* activityCount.h
 */
#ifndef _STAT_ACTIVITYCOUNT_H
#define _STAT_ACTIVITYCOUNT_H

#include <boost/scoped_array.hpp>

namespace osl
{
  namespace stat
  {
    class ActivityCount
    {
    protected:
      boost::scoped_array<int> counts;
      const unsigned int length;
    public:
      explicit ActivityCount(unsigned int length);
      ~ActivityCount();
      void add(unsigned int index)
      {
	assert(index < length);
	counts[index]++;
      }
      void show(const char *filename);
    };
  } // namespace stat
} // namespace osl


#endif /* _STAT_ACTIVITYCOUNT_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
