/* weightRecorder.h
 */
#ifndef _WEIGHTRECORDER_H
#define _WEIGHTRECORDER_H

#include <string>

namespace gpsshogi
{
  namespace stat
  {
    class WeightRecorder
    {
      std::string basename;
    public:
      explicit WeightRecorder(const char *base) : basename(base)
      {
      }
      void write(int id, size_t length, const double *data) const;
      static void write(const char *filename, size_t length, 
			const double *data);
    };
  }
  using stat::WeightRecorder;
}

#endif /* _WEIGHTRECORDER_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
