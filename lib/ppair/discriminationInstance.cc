/* discriminationInstance.cc
 */
#include "osl/ppair/discriminationInstance.h"

void osl::ppair::DiscriminationInstance::clear()
{
    data.clear();
}
void osl::ppair::DiscriminationInstance::show()
{
    printf("%d %d", (positiveExample ? 1 : -1),
	   data.size());
    for (size_t i=0; i<data.size(); ++i)
	printf(" %d %d", data[i].id, data[i].val);
    printf("\n");
    // fflush(stdout);
}

/* ------------------------------------------------------------------------- */
// ;;; Local Variables:
// ;;; mode:c++
// ;;; c-basic-offset:2
// ;;; End:
