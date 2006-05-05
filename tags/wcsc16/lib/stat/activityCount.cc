/* activityCount.cc
 */
#include "osl/stat/activityCount.h"
#include <algorithm>
#include <cstdio>

osl::stat::
ActivityCount::ActivityCount(size_t l)
  : counts(new int[l]), length(l)
{
  std::fill(&counts[0], &counts[length], 0);
}

osl::stat::
ActivityCount::~ActivityCount()
{
}

void osl::stat::
ActivityCount::show(const char *filename)
{
  FILE *fp = fopen(filename, "w");
  for (unsigned int i=0; i<length; ++i)
  {
    fprintf(fp, "%d\n", counts[i]);
  }
  fclose(fp);
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
