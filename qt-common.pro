OSL_LIB *= lib
equals(OSL_LIB, lib) {
LIBS += -L../../../osl/lib -losl
} else {
LIBS += -L../../../osl/release -losl
}
OSL_MALLOC *= pool
equals(OSL_MALLOC, pool) {
DEFINES += USE_GPL_POOL_ALLOCATOR
} else { 
LIBS += -L../../../osl/lib/third_party/tcmalloc -ltcmalloc
}
