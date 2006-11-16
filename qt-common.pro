contains(TEMPLATE, app) {
 OSL_LIB *= lib
 equals(OSL_LIB, lib) {
 LIBS += -L../../../osl/lib -losl_search -losl_board -lboost_filesystem$$BOOST_POSTFIX
 } else {
 LIBS += -L../../../osl/release -losl_search -losl_board -lboost_filesystem$$BOOST_POSTFIX
 }
}

OSL_MALLOC *= pool
TCMALLOC *= tcmalloc-0.8

equals(OSL_MALLOC, pool) {
DEFINES += USE_GPL_POOL_ALLOCATOR
} else { 
  contains(TEMPLATE, app) {
    LIBS += -L../../../osl/lib/third_party/$$TCMALLOC -ltcmalloc
  }
}
