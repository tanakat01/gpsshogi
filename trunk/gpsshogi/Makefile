ETAGS ?= etags
DOXYGEN ?= doxygen

all : 
	$(MAKE) -j 4 -C lib
	$(MAKE) -j 4 -C test
	$(MAKE) -j 4 -C sample
prof : 
	$(MAKE) PROFILE=true -j 4 -C lib
	$(MAKE) PROFILE=true -j 4 -C test mtdfTest
	./test/mtdfTest 1>mtdfTest.log 2> mtdfTest.err
	gprof ./test/mtdfTest > ./mtdfTest.prof
clean:
	$(MAKE) -C lib clean
	$(MAKE) -C test clean
	$(MAKE) -C sample clean

tags:
	-rm TAGS
	for d in include/osl lib; do \
          find $$d \( -name "*.h" -o -name "*.cc" -o -name "*.tcc" \) -exec $(ETAGS) --append --language=c++ {} \;; \
	done
html:
	cd doc; $(DOXYGEN)
