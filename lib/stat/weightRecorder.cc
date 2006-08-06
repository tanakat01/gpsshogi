/* weightRecorder.cc
 */
#include "gpsshogi/stat/weightRecorder.h"
#include <iostream>
#include <sstream>
#include <cstdio>
#include <cassert>

void gpsshogi::WeightRecorder::
write(int id, size_t length, const double *data) const
{
    std::stringstream ss;
    ss << basename << id;
    const std::string filename = ss.str();
    write(filename.c_str(), length, data);
}

void gpsshogi::WeightRecorder::
write(const char *filename, size_t length, const double *data)
{
    FILE *fp = fopen(filename, "w");
    assert(fp);
    for (size_t i=0; i<length; ++i)
    {
	fprintf(fp, "%f\n", data[i]);
    }
    fclose(fp);
    std::cerr << "saved " << filename << std::endl << std::flush;
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
