/* discriminationInstance.cc
 */
#include "osl/ppair/discriminationInstance.h"
#include <cstdio>

void osl::ppair::DiscriminationInstance::show()
{
    printf("%d %u", value, (unsigned int)data.size());
    for (size_t i=0; i<data.size(); ++i)
	printf(" %u %d", (unsigned int)data[i].id, data[i].val);
    printf("\n");
    // fflush(stdout);
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
