
all : 
	make -j 4 -C lib
	make -j 4 -C test


clean:
	make -C lib clean
	make -C test clean
