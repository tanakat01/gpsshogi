all : 
	$(MAKE) DEBUG=$(DEBUG) -j 4 -C lib
	$(MAKE) DEBUG=$(DEBUG) -j 4 -C test
prof : 
	$(MAKE) PROFILE=true -j 4 -C lib
	$(MAKE) PROFILE=true -j 4 -C test mtdfTest
	./test/mtdfTest 1>mtdfTest.log 2> mtdfTest.err
	gprof ./test/mtdfTest > ./mtdfTest.prof
clean:
	$(MAKE) -C lib clean
	$(MAKE) -C test clean

ETAGS = etags
tags:
	-rm TAGS
	for d in include/osl lib; do \
          find $$d \( -name "*.h" -o -name "*.cc" \) -exec $(ETAGS) --append --language=c++ {} \;; \
	done
