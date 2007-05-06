#ifndef _CAPTUREANNOTATIONS_H
#define _CAPTUREANNOTATIONS_H

#include "osl/misc/carray.h"
#include <iosfwd>
namespace osl
{
  namespace ppair
  { 
    /**
     * 1»î¹ç¤Îannotation
     */
    class CaptureAnnotations
    {
      CArray<signed char, 256> annotations;
      static const int granularity = 50;
      static const int winValue = 127;
    public:
      CaptureAnnotations();
      void setAnnotation(size_t i, int val)
      {
	annotations[i] = val / granularity;
	assert(annotations[i] < winValue);
	assert(annotations[i] > -winValue);
      }
      void setWin(size_t i)
      {
	annotations[i] = winValue;
      }
      void setLose(size_t i)
      {
	annotations[i] = -winValue;
      }
  
      int getAnnotation(size_t i) const
      {
	return annotations[i] * granularity;
      }  
      bool isTerminal(size_t i) const
      {
	return (annotations[i] == winValue) || (annotations[i] == -winValue);
      }  
      void dumpTo(std::ostream& os);
      bool loadFrom(std::istream& is);
    };
  } // namespace ppair
} // namespace osl

#endif /* _CAPTUREANNOTATIONS_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
