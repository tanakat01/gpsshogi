GPSSHOGI_HOME = ../..
include $(GPSSHOGI_HOME)/makefile.conf
-include makefile.local

# type make RELEASE=yes to build optimized programs
# type make DEBUG=yes to build programs for debugging

LDFLAGS +=  -L$(OSL_LIB_DIR)
LOADLIBES = -losl -lm 

ifeq ($(CXX),icc)
INCLUDES += -I/usr/local/include
OTHERFLAGS = -w1
ifndef RELEASE
CXXOPTFLAGS = -O
OTHERFLAGS +=  -DDEBUG
else
CXXOPTFLAGS = -O3
OTHERFLAGS += -wp_ipo -ipo_obj -unroll8 -DNDEBUG
#PROF = -prof_use
endif
LDFLAGS +=  -L/opt/intel/compiler70/ia32/lib
else
OTHERFLAGS = -pipe -Wall $(CPUOPTION)
ifdef PROFILE
PROF = -g -pg
endif
ifdef DEBUG
CXXOPTFLAGS = -O0
OTHERFLAGS += -g -DDEBUG
else
CXXOPTFLAGS = -O2 
OTHERFLAGS += -frename-registers -funroll-loops -finline-limit=12000
ifndef PROF
OTHERFLAGS += -fomit-frame-pointer
endif
ifdef RELEASE
CXXOPTFLAGS = $(RELEASE_CXX_OPTFLAGS)
OTHERFLAGS += -DNDEBUG
endif
endif
LDFLAGS +=  -L$(CXX_HOME)/lib -Wl,-rpath,$(CXX_HOME)/lib
endif

LDFLAGS += $(PROF)

CXXFLAGS =  $(PROF) $(OTHERFLAGS) $(CXXOPTFLAGS) $(INCLUDES) $(ADDITIONALFLAGS)

SRCS = evalrecord.cc analyzerecord.cc extract.cc checkstat.cc

OBJS = $(SRCS:.cc=.o)
PROGRAMS = $(SRCS:.cc=)
CC = $(CXX)

# CC, LDFLAGS, LOADLIBES を定義しておくと
# %.o から % を勝手に作ってくれるので
# 特別なもの以外は書く必要がない

all: $(OBJS) $(PROGRAMS)
$(PROGRAMS): $(OSL_LIB_DIR)/libosl.a 

clean: 
	rm -f core *.o $(PROGNAME) nohup.out *~
distclean: clean 
	rm -f *~

-include $(patsubst %.cc,.deps/%.cc.d,$(SRCS))

### 実験
# time ./evalrecord-r -N 40000 -l 200000 -k ../../data/kisen/01.kif -o pdp40k-r.txt
pdp1-2k.txt:
	time ./evalrecord -N 1 -l 2000 -k ../../data/kisen/01.kif -o $@
pdp40k-2k.txt:
	time ./evalrecord -N 40000 -l 2000 -k ../../data/kisen/01.kif -o $@
pdp40k-20k.txt:
	time ./evalrecord -N 40000 -l 20000 -k ../../data/kisen/01.kif -o $@
pdp40k-200k.txt:
	time ./evalrecord -N 40000 -l 200000 -k ../../data/kisen/01.kif -o $@
# などで，証明木と反証木の大きさを得る
# time ./analyzerecord -N 10000 -k ../../data/kisen/01.kif -o property10k.txt
# などで，予測材料を集める

## 基礎データ
# - 詰まない木の大きさ $6>1 の時だけ収集
disproof-log2.hist: pdp40k-r.txt
	awk '$$6 > 1 {print log($$6)/log(2)}' $< | histogram.pl 1 > $@
disproof.hist: pdp40k-r.txt
	awk '$$6 > 1 {print $$6}' $< | histogram.pl 16 > $@
disproof.eps: disproof-log2.hist
	echo "set term postscript eps 22; set out '$@'; set format x '2^%g'; \
	set xlabel 'size of trees'; \
	set ylabel 'frequencies'; \
	plot '$<' t 'histogram of size of disproof trees' w steps " | gnuplot 
# - 詰めろの木の大きさ $7>0 の時だけ収集
tsumero-log2.hist: pdp40k-r.txt
	awk '$$7 > 0 {print log($$7)/log(2)}' $< | histogram.pl 1 > $@
tsumero.hist: pdp40k-r.txt
	awk '$$7 > 0 {print $$7}' $< | histogram.pl 16 > $@
tsumero.eps: tsumero-log2.hist
	echo "set term postscript eps 22; set out '$@'; set format x '2^%g'; \
	set xlabel 'size of trees'; \
	set ylabel 'frequencies'; \
	plot '$<' t 'histogram of size of proof trees' w steps " | gnuplot 

# テスト用データ
test/tsumero:
	-mkdir -p $@
	./extract.pl -t -o "$@/" -N 2000 -F 100000 < pdp-100000-r.txt
# (pure) data/pdp0-2146.txt
test/disproof:
	-mkdir -p $@
	./extract.pl -d -o "$@/" -N 500 -F 100000 <  pdp-100000-r.txt
# (pure) data/pdp0-2146.txt
#test/disproof.plain
# cd test/disproof
# $(OSL_HOME)/sample/checkstat-r -P -D -v -l 4000000 -F FILES -T ../disproof.plain
test/tsumero.plain.eps: test/tsumero.plain
	echo "set term postscript eps 22; set out '$@'; \
	set logscale xy; set xlabel 'size of proof trees'; \
	set ylabel 'number of nodes searched'; \
	plot '$<' every 8 t 'proof trees size v.s. #nodes' \
	" | gnuplot 
test/disproof.plain.eps: test/disproof.plain
	echo "set term postscript eps 22; set out '$@'; \
	set logscale xy; set xlabel 'size of disproof trees'; \
	set ylabel 'number of nodes searched'; \
	plot '$<' every 8 t 'disproof trees size v.s. #nodes' \
	" | gnuplot 
test/p500-null-null.eps: test/p500-null-null.txt
	echo "set term postscript eps 22; set out '$@'; \
	set logscale xy; set xlabel 'size of proof trees'; \
	set ylabel 'number of nodes searched'; \
	plot '$<' every 8 t 'proof trees size v.s. #nodes' \
	" | gnuplot 
test/d500-null.eps: test/d500-null.txt
	echo "set term postscript eps 22; set out '$@'; \
	set logscale xy; set xlabel 'size of disproof trees'; \
	set ylabel 'number of nodes searched'; \
	plot '$<' every 8 t 'disproof trees size v.s. #nodes' \
	" | gnuplot 
