GPSSHOGI_HOME = ../..
include $(GPSSHOGI_HOME)/makefile.conf
-include makefile.local

# type make RELEASE=yes to build optimized programs
# type make DEBUG=yes to build programs for debugging

LDFLAGS =  -L$(OSL_LIB_DIR)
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
OTHERFLAGS += -frename-registers -funroll-loops -Winline -finline-limit=12000
ifndef PROF
OTHERFLAGS += -fomit-frame-pointer
endif
ifdef RELEASE
OTHERFLAGS += -DNDEBUG
endif
endif
LDFLAGS +=  -L$(CXX_HOME)/lib -Wl,-rpath,$(CXX_HOME)/lib
endif

LDFLAGS += $(PROF)

CXXFLAGS =  $(PROF) $(OTHERFLAGS) $(CXXOPTFLAGS) $(INCLUDES) $(ADDITIONALFLAGS)

SRCS = evalrecord.cc analyzerecord.cc

PROGRAMS = $(SRCS:.cc=)
CC = $(CXX)

# CC, LDFLAGS, LOADLIBES を定義しておくと
# %.o から % を勝手に作ってくれるので
# 特別なもの以外は書く必要がない

all: $(PROGRAMS)
$(PROGRAMS): $(OSL_LIB_DIR)/libosl.a 

clean: 
	rm -f core *.o $(PROGNAME) nohup.out *~
distclean: clean 
	rm -f *~

-include $(patsubst %.cc,.deps/%.d,$(SRCS))

### 実験
# time ./evalrecord-r -N 40000 -l 200000 -k ../../data/kisen/01.kif -o pdp40k-r.txt
# などで，証明木と反証木の大きさを得る
# time ./analyzerecord -N 40000 -k ../../data/kisen/01.kif -o property40k.txt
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
