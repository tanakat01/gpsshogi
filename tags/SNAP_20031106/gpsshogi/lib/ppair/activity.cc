/* activity.cc
 */
#include "osl/ppair/activity.h"
#include "osl/ppair/indexList.h"
#include <cstdio>

void osl::ppair::
Activity::load(const char *filename, int threshold)
{
  FILE *fp = fopen(filename, "r");
  assert(fp);
  for (size_t i=0; i<PiecePairEvalTable::maxPairIndex; ++i)
  {
    int occur;
    fscanf(fp, "%d", &occur);
    if (occur > threshold)
      counts.set(i);
  }
  fclose(fp);
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
