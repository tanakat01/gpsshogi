/* weightRecorder.h
 */
#ifndef _WEIGHTRECORDER_H
#define _WEIGHTRECORDER_H

#include <string>
#include <sstream>
#include <cstdio>
class WeightRecorder
{
  std::string basename;
public:
  explicit WeightRecorder(const char *base) : basename(base)
  {
  }
  void write(int id, size_t length, const double *data) const
  {
    std::stringstream ss;
    ss << basename << id;
    const std::string filename = ss.str();
    write(filename.c_str(), length, data);
  }
  static void write(const char *filename, size_t length, 
		    const double *data)
  {
    FILE *fp = fopen(filename, "w");
    assert(fp);
    for (size_t i=0; i<length; ++i)
    {
      fprintf(fp, "%f\n", data[i]);
    }
    fclose(fp);
  }
};


#endif /* _WEIGHTRECORDER_H */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
