
all : 
	make -j 4 -C lib
	make -j 4 -C test

prof : 
	make PROFILE=true -j 4 -C lib
	make PROFILE=true -j 4 -C test mtdfTest
	./test/mtdfTest 1>mtdfTest.log 2> mtdfTest.err
	gprof ./test/mtdfTest > ./mtdfTest.prof
clean:
	make -C lib clean
	make -C test clean
