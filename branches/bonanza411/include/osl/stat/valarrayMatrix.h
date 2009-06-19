/* valarrayMatrix.h
 */

#ifndef STAT_VALARRAY_MATRIX
#define STAT_VALARRAY_MATRIX

#include "osl/stat/sliceIterator.h"
#include <numeric>
#include <cmath>
#include <iosfwd>

/** 
 * a bit different version from Stroustrup's example. 
 * :TODO: 
 * - use of allocator
 */

namespace osl
{
  namespace stat
  {
    template<class T> class ValarrayMatrix;
    template<class T> 
    bool operator==(const ValarrayMatrix<T>&, const ValarrayMatrix<T>&);
    template<class T> std::istream& operator>>(std::istream&, ValarrayMatrix<T>&);

    template<class T>
    class ValarrayMatrix
    {
      std::valarray<T> m_v;
      unsigned int m_d1, m_d2;
    public:
      // CREATORS
      ValarrayMatrix();
      ValarrayMatrix(unsigned int n_rows, unsigned int n_cols, double initial=0);
      ValarrayMatrix(const ValarrayMatrix& s);
      ~ValarrayMatrix();
    
      // MANIPULATORS
      ValarrayMatrix& operator=(const ValarrayMatrix& s)
      {
	if (this != &s)
	{
	  resize(s.m_d1, s.m_d2);
	  m_v  = s.m_v;
	}
	return *this;
      }
      void resize(unsigned int n_rows, unsigned int n_cols)
      {
	m_d1 = n_rows;
	m_d2 = n_cols;
	if (m_v.size() != m_d1*m_d2)
	  m_v.resize(m_d1*m_d2, 0.0);
      }
      T& operator()(unsigned int r, unsigned int c)
      { return rowIterator(r)[c]; }
      SliceIterator<T> rowIterator(unsigned int i)
      { return SliceIterator<T>(&m_v, row(i)); }
      SliceIterator<T> colIterator(unsigned int i)
      { return SliceIterator<T>(&m_v, col(i)); }
      /** path for efficiency
       *
       * This violates encapsulation, 
       * but required to get writable slice_array.
       */
      std::valarray<T>& array()	{ return m_v; }

      // ACCESSORS
      /** To get slice_array of row, use array()[row(i)] 
       * 
       * :COMPILER: 000802:
       * The assignment of slice_array by slice_array such as
       * 	m.array()[m.row(2)] += m.array()[m.row(0)];
       * causes SILENT DISASTER in g++ 2.95.2.  Use assignment by std::valarray
       * 	m.array()[m.row(2)] += m.const_array()[m.row(0)];
       * 	m.array()[m.row(2)] += m.copy_row(0);
       * instead
       * see http://gcc.gnu.org/ml/gcc-bugs/2000-02/msg00058.html
       */
      std::slice row(unsigned int i) const 
      { 
	mat_assert(i < nrows());
	return std::slice(i, m_d2, m_d1); 
      }
      std::slice col(unsigned int i) const 
      { 
	mat_assert(i < ncols());
	return std::slice(i*m_d1, m_d1, 1); 
      }
      unsigned int size() const	{ return m_d1*m_d2; }
      /** number of rows */
      unsigned int dim1() const	{ return m_d1; }
      unsigned int nrows() const	{ return m_d1; }
      /** number of cols */
      unsigned int dim2() const	{ return m_d2; }
      unsigned int ncols() const	{ return m_d2; }

      T operator()(unsigned int r, unsigned int c) const
      { return rowIterator(r)[c]; }
      std::valarray<T> copy_row(unsigned int i) const
      { return const_array()[row(i)]; }
      std::valarray<T> copy_col(unsigned int i) const
      { return const_array()[col(i)]; }

      SliceConstIterator<T> rowIterator(unsigned int i) const
      { return SliceConstIterator<T>(&m_v, row(i)); }
      SliceConstIterator<T> colIterator(unsigned int i) const
      { return SliceConstIterator<T>(&m_v, col(i)); }
      const std::valarray<T>& const_array() const	{ return m_v; }

      friend bool operator==<>(const ValarrayMatrix<T>&, 
			       const ValarrayMatrix<T>&);
      friend std::istream& operator>><>(std::istream&, ValarrayMatrix<T>&);

      bool equals(const ValarrayMatrix<T>&, double eps) const;
      ValarrayMatrix<T> transpose() const;

      static ValarrayMatrix<T> identityMatrix(int dim);
    private:
    };

    template<class T> 
    ValarrayMatrix<T> operator*(const ValarrayMatrix<T>& lhs, 
			      const ValarrayMatrix<T>& rhs);
  } // namespace stat
} // namespace osl

template<class T> inline
bool osl::stat::operator==(const ValarrayMatrix<T>& l, const ValarrayMatrix<T>& r)
{
  // return (l.m_d1 == r.m_d1) && (l.m_d2 == r.m_d2) && (*l.m_v == *r.m_v);
  if (! (l.m_d1 == r.m_d1) && (l.m_d2 == r.m_d2)) return false;

  // now both m_v have the same size
  return std::equal(&(l.m_v)[0], &(l.m_v)[l.m_v.size()], &(r.m_v)[0]);
}

template<class T>
osl::stat::
ValarrayMatrix<T>::ValarrayMatrix() : m_v(0), m_d1(0), m_d2(0) 
{
}
template<class T>
osl::stat::
ValarrayMatrix<T>::ValarrayMatrix(unsigned int n_rows, unsigned int n_cols, double initial)
  : m_v(initial, n_rows*n_cols), m_d1(n_rows), m_d2(n_cols)
{
}
template<class T>
osl::stat::
ValarrayMatrix<T>::ValarrayMatrix(const ValarrayMatrix& s)
  : m_v(s.m_v), m_d1(s.m_d1), m_d2(s.m_d2)
{
}
template<class T>
osl::stat::
ValarrayMatrix<T>::~ValarrayMatrix() 
{
}

template<class T>
bool osl::stat::
ValarrayMatrix<T>::equals(const ValarrayMatrix<T>& r, double eps) const
{
  if (! (m_d1 == r.m_d1) && (m_d2 == r.m_d2)) 
    return false;

  for (unsigned int i=0; i<m_v.size(); ++i)
  {
    if (fabs((m_v)[i] - (r.m_v)[i]) > eps)
      return false;
  }
  return true;
}

template<class T>
osl::stat::ValarrayMatrix<T> osl::stat::
ValarrayMatrix<T>::identityMatrix(int dim)
{
  ValarrayMatrix<T> result(dim, dim);
  for (int i=0; i<dim; ++i)
  {
    result(i,i) = 1;
  }
  return result;
}

template<class T>
osl::stat::ValarrayMatrix<T> osl::stat::
ValarrayMatrix<T>::transpose() const
{
  ValarrayMatrix<T> result(m_d2, m_d1);
  for (unsigned int i=0; i<ncols(); ++i)
  {
    result.array()[result.row(i)] = copy_col(i);
  }
  return result;
}

// naive product
template<class T>
osl::stat::ValarrayMatrix<T> 
osl::stat::operator*(const ValarrayMatrix<T>& lhs,
		     const ValarrayMatrix<T>& rhs)
{
  mat_assert(lhs.ncols() == rhs.nrows());
  ValarrayMatrix<T> result(lhs.nrows(), rhs.ncols());
  for (unsigned int r=0; r<lhs.nrows(); ++r)
  {
    for (unsigned int c=0; c<rhs.ncols(); ++c)
    {
      std::valarray<T> a = lhs.const_array()[lhs.row(r)];
      std::valarray<T> b = rhs.const_array()[rhs.col(c)];
      result(r,c) = std::inner_product(&a[0], &a[lhs.ncols()],
				       &b[0], 0.0);
    }
  }
  return result;
}

template<class T>
std::valarray<T> osl::stat::operator*(const ValarrayMatrix<T>& lhs,
				      const std::valarray<T>& rhs)
{
  mat_assert(lhs.ncols() == rhs.size());
  std::valarray<T> result(lhs.nrows());
  // std::valarray<T> r_copy(rhs);
  for (unsigned int r=0; r<lhs.nrows(); ++r)
  {
#if 0
    std::valarray<T> a = lhs.const_array()[lhs.row(r)];
    result[r] = std::inner_product(&a[0], &a[lhs.ncols()],
				   &r_copy[0], 0.0);
#else
    result[r] = 0;
    SliceConstIterator<T> row = lhs.rowIterator(r);
    for (unsigned int c=0; c<rhs.size(); ++c)
      result[r] += row[c]*rhs[c];
#endif
  }
  return result;
}

#endif /* STAT_VALARRAY_MATRIX */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
