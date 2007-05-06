/* captureAnnotations.cc
 */
#include "osl/ppair/captureAnnotations.h"
#include <iostream>
osl::ppair::
CaptureAnnotations::CaptureAnnotations()
{
    std::fill(annotations.begin(), annotations.end(), (signed char)0);
}
void osl::ppair::
CaptureAnnotations::dumpTo(std::ostream& os)
{
    os.write(reinterpret_cast<const char*>(&*annotations.begin()), 
	     sizeof(annotations));
}
bool osl::ppair::
CaptureAnnotations::loadFrom(std::istream& is)
{
    is.read(reinterpret_cast<char*>(&*annotations.begin()), 
	    sizeof(annotations));
    return is;
}

/* ------------------------------------------------------------------------- */
