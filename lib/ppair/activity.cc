/* activity.cc
 */
#include "osl/ppair/activity.h"
#include <algorithm>
#include <cstdio>

osl::ppair::
Activity::Activity()
  : counts(PiecePairEvalTable::maxPairIndex)
{
}

osl::ppair::
Activity::~Activity()
{
}

void osl::ppair::
Activity::load(const char *filename, int threshold)
{
  std::fill(counts.begin(), counts.end(), false);
  FILE *fp = fopen(filename, "r");
  assert(fp);
  for (size_t i=0; i<PiecePairEvalTable::maxPairIndex; ++i)
  {
    int occur;
    fscanf(fp, "%d", &occur);
    if (occur > threshold)
      counts.at(i) = true;
  }
  fclose(fp);
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
