/* indexCache.h
 */
#ifndef _INDEXCACHE_H
#define _INDEXCACHE_H

#include "osl/stl/vector.h"
#include "osl/misc/fixedCapacityVector.h"
#include <algorithm>

namespace gpsshogi
{
  template <size_t Capacity>
  struct IndexCache
  {
    FixedCapacityVector<std::pair<int,double>,Capacity> indices;
    void add(int index, double coef) 
    {
      indices.push_back(std::make_pair(index, coef));
    }
    void uniqWrite(vector<std::pair<int, double> >& out,
		   size_t offset);
  };    

  template <size_t Capacity>
  struct IndexCacheI
  {
    FixedCapacityVector<std::pair<int,int>,Capacity> indices;
    void add(int index, int coef) 
    {
      indices.push_back(std::make_pair(index, coef));
    }
    void uniqWrite(vector<std::pair<int, int> >& out,
		   size_t offset);
  };    
}

template <size_t Capacity>
void gpsshogi::
IndexCache<Capacity>::uniqWrite(vector<std::pair<int, double> >& out,
				size_t offset)
{
  std::sort(indices.begin(), indices.end());
  // uniq
  int cur = -1;
  double cur_weight = 0.0;
  
  for (size_t i=0; i < indices.size(); ++i) {
    if (indices[i].first != cur) {
      if (cur >= 0 && cur_weight != 0.0) {
	out.push_back(std::make_pair(cur+offset, cur_weight));
      }
      cur = indices[i].first;
      cur_weight = 0.0;
    }
    cur_weight += indices[i].second;
  }
  if (cur >= 0 && cur_weight != 0.0)
    out.push_back(std::make_pair(cur+offset, cur_weight));
}

template <size_t Capacity>
void gpsshogi::
IndexCacheI<Capacity>::uniqWrite(vector<std::pair<int, int> >& out,
				 size_t offset)
{
  std::sort(indices.begin(), indices.end());
  // uniq
  int cur = -1;
  int cur_weight = 0;
  
  for (size_t i=0; i < indices.size(); ++i) {
    if (indices[i].first != cur) {
      if (cur >= 0 && cur_weight != 0) {
	out.push_back(std::make_pair(cur+offset, cur_weight));
      }
      cur = indices[i].first;
      cur_weight = 0;
    }
    cur_weight += indices[i].second;
  }
  if (cur >= 0 && cur_weight != 0)
    out.push_back(std::make_pair(cur+offset, cur_weight));
}

#endif /* _INDEXCACHE_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
