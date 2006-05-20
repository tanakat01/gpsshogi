contains(TEMPLATE, app) {
 OSL_LIB *= lib
 equals(OSL_LIB, lib) {
 LIBS += -L../../../osl/lib -losl_search -losl_board -lboost_filesystem
 } else {
 LIBS += -L../../../osl/release -losl_search -losl_board -lboost_filesystem
 }
}
OSL_MALLOC *= pool
equals(OSL_MALLOC, pool) {
DEFINES += USE_GPL_POOL_ALLOCATOR
} else { 
  contains(TEMPLATE, app) {
    LIBS += -L../../../osl/lib/third_party/tcmalloc -ltcmalloc
  }
}
