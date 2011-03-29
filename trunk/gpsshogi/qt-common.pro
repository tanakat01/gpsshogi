isEmpty(OSL_HOME_QT) {
  OSL_HOME_QT = ../../../osl
}

contains(TEMPLATE, app) {
 OSL_LIB *= lib
 equals(OSL_LIB, lib) {
 LIBPATH += $$OSL_HOME_QT/lib
 LIBS += -losl_search -losl_board -lboost_filesystem$$BOOST_POSTFIX
 } else {
 LIBPATH += $$OSL_HOME_QT/release 
 LIBS += -losl_search -losl_board -lboost_filesystem$$BOOST_POSTFIX
 }
}

// OSL_MALLOC *= pool
isEmpty(TCMALLOC) {
  TCMALLOC = tcmalloc-0.93
}
isEmpty(TCMALLOC_NAME) {
  TCMALLOC_NAME = tcmalloc
}
contains(OSL_MALLOC,tbb) {
  DEFINES += USE_TBB_SCALABLE_ALLOCATOR
  contains(TEMPLATE, app) {
    LIBS += -ltbbmalloc
  }
}
contains(OSL_MALLOC,pool) {
  DEFINES += USE_BOOST_POOL_ALLOCATOR1
}
contains(OSL_MALLOC,tcmalloc) {
  contains(TEMPLATE,app) {
       LIBPATH += $$OSL_HOME_QT/lib/third_party/$$TCMALLOC
       LIBS += -l$$TCMALLOC_NAME
  }
}

isEmpty(RPATH) {
  RPATH *= -Wl,-rpath,
}

equals(USE_TOKYO_CABINET,1) {
  DEFINES += USE_TOKYO_CABINET=$$USE_TOKYO_CABINET
}
