/* activity.cc
 */
#include "osl/ppair/activity.h"
#include "osl/ppair/indexList.h"
#include <cstdio>

void osl::ppair::
Activity::load(const char *filename, int threshold)
{
  FILE *fp = fopen(filename, "r");
  for (size_t i=0; i<PiecePairEvalTable::maxPairIndex; ++i)
  {
    int occur;
    fscanf(fp, "%d", &occur);
    if (occur > threshold)
      counts.set(i);
  }
  fclose(fp);
}

size_t osl::ppair::
Activity::cleanUp(IndexList& l) const
{
  IndexList cleaned;
  size_t num = 0;
  for (IndexList::const_iterator p=l.begin(); p!=l.end(); ++p)
  {
    unsigned int i1, i2;
    PiecePairEvalTable::meltIndex(*p, i1, i2);
    const unsigned int index = 
      PiecePairEvalTable::canonicalIndexOf(i1, i2);
    if (isEnough(index))
    {
      ++num;
      cleaned.push_back(index);
    }
  }
  l.clear();
  for (IndexList::const_iterator p=cleaned.begin(); p!=cleaned.end(); ++p)
    l.push_back(*p);
  return num;
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
