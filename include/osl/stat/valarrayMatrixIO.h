/* valarrayMatrixIO.h
 */
#ifndef STAT_VALARRAY_MATRIXIO
#define STAT_VALARRAY_MATRIXIO

#include "osl/stat/valarrayMatrix.h"
#include <iostream>

namespace osl
{
  namespace stat
  {
    template<class T> 
    std::ostream& operator<<(std::ostream&, const ValarrayMatrix<T>&);
    template<class T> 
    std::istream& operator>>(std::istream&, ValarrayMatrix<T>&);

    template<class T> 
    std::ostream& operator<<(std::ostream& is, const std::valarray<T>& v);
    template<class T> 
    std::istream& operator>>(std::istream& is, std::valarray<T>& v);
  } // namespace stat
} // namespace osl

template<class T>
std::ostream& osl::stat::
operator<<(std::ostream& os, const ValarrayMatrix<T>& m)
{
  os << m.dim1() << " " << m.dim2() << std::endl;
  for (unsigned int r=0; r<m.dim1(); r++)
  {
    for (unsigned int c=0; c<m.dim2(); c++)
    {
      os << m(r,c) << " ";
    }
    os << std::endl;
  }
  return os;
}

template<class T>
std::istream& osl::stat::
operator>>(std::istream& is, ValarrayMatrix<T>& s)
{
  unsigned int d1, d2;
  is >> d1 >> d2;
  if (! is) return is;
	
  s.resize(d1, d2);
  T val;
  for (unsigned int r=0; r<d1; r++)
  {
    for (unsigned int c=0; c<d2; c++)
    {
      if (! (is >> val)) return is;
      s(r,c) = val;
    }
  }
  return is;
}


template<class T>
std::istream& osl::stat::
operator>>(std::istream& is, std::valarray<T>& v)
{
  unsigned int size;
  if (! (is >> size))
    return is;

  v.resize(size);
  for (unsigned int i=0; i<size; ++i)
    is >> v[i];

  return is;
}

template<class T>
std::ostream& osl::stat::operator<<(std::ostream& os, 
				    const std::valarray<T>& v)
{
  os << v.size() << "\n";
  for (unsigned int i=0; i<v.size(); ++i)
    os << v[i] << "\n";
  return os;
}

#endif /* STAT_VALARRAY_MATRIXIO */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
