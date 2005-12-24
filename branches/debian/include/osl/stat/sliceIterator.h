/* sliceIterator.h
 */

#ifndef STAT_SLICEITERATOR
#define STAT_SLICEITERATOR

#include <valarray>

#ifdef __MATRIX_DEBUG
#  include <cassert>
#  define mat_assert(x) assert(x)
#else
#  define mat_assert(x)
#endif

namespace osl
{
  namespace stat
  {
    template<class T> class SliceIterator;
    template<class T>
    bool operator==(const SliceIterator<T>& l, const SliceIterator<T>& r);

    /** iterator for slice */
    template<class T>
    class SliceIterator
    {
      ::std::valarray<T> *m_v;
      ::std::slice m_s;
      unsigned int m_curr;

      T& ref(unsigned int i) const
      { 
	mat_assert(i < m_s.size());
	unsigned int vi = m_s.start()+i*m_s.stride();
	mat_assert(vi < m_v->size());
	return (*m_v)[vi]; 
      }
    public:
      // CREATORS
      SliceIterator(::std::valarray<T> *v, ::std::slice s) : m_v(v), m_s(s), m_curr(0) {}
      // MANIPULATORS
      SliceIterator& operator++() { m_curr++; return *this; }
      const SliceIterator operator++(int)
      { SliceIterator t = *this; ++(*this); return t; }
      T& operator[](unsigned int i) { return ref(m_curr = i); }
      T& operator*() { return ref(m_curr); }
	
      // ACCESSORS
      SliceIterator end() const
      {
	SliceIterator t = *this;
	t.m_curr = m_s.size();
	return t;
      }
	
      friend 
      bool operator==<>(const SliceIterator&, const SliceIterator&);
    };

    /** const_iterator for slice */
    template<class T>
    class SliceConstIterator
    {
      const ::std::valarray<T> *m_v;
      ::std::slice m_s;
      unsigned int m_curr;

      T ref(unsigned int i) const
      { 
	mat_assert(i < m_s.size());
	unsigned int vi = m_s.start()+i*m_s.stride();
	mat_assert(vi < m_v->size());
	return (*m_v)[vi]; 
      }
    public:
      // CREATORS
      SliceConstIterator(const ::std::valarray<T> *v, ::std::slice s)
	: m_v(v), m_s(s), m_curr(0) {}
      // MANIPULATORS
      SliceConstIterator& operator++() { m_curr++; return *this; }
      SliceConstIterator& operator++(int)
      { SliceConstIterator t = *this; t.m_curr++; return t; }
      T operator[](unsigned int i) { return ref(m_curr = i); }
      T operator*() { return ref(m_curr); }
	
      // ACCESSORS
      SliceConstIterator end() const
      {
	SliceConstIterator t = *this;
	t.m_curr = m_s.size();
	return t;
      }
	
    };
  } // namespace stat
} // namespace osl

template<class T> inline
bool osl::stat::
operator==(const SliceIterator<T>& l, const SliceIterator<T>& r)
{
  return (l.m_curr == r.m_curr)&&(l.m_s.stride == r.m_s.stride)
    &&(l.m_s.start == r.m_s.start);
}


#endif /* STAT_SLICEITERATOR */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
