GPSSHOGI_HOME = ../../..
include $(GPSSHOGI_HOME)/makefile.conf
-include makefile.local

RAW_DATA = ../pdp787-200k.txt

tree-figs: \
 tsumero-proof-tree.scat tsumero-disproof-tree.scat \
 escape-proof-tree.scat escape-disproof-tree.scat

## 基礎データ
# - 王手回避
escape-proof.scat: $(RAW_DATA)
	awk '$$3==0{print $$5, $$6}' < $< > $@
escape-disproof.scat: $(RAW_DATA)
	awk '$$3==1{print $$5, $$6}' < $< > $@
escape-unknown.scat: $(RAW_DATA)
	awk '$$3==2{print $$5, $$6}' < $< > $@
# - 即詰
sokudumi-proof.scat: $(RAW_DATA)
	awk '$$7==0{print $$9, $$10}' < $< > $@
sokudumi-disproof.scat: $(RAW_DATA)
	awk '$$7==1{print $$9, $$10}' < $< > $@
# - 詰めろ
tsumero-proof.scat: $(RAW_DATA)
	awk '$$11==0{print $$13, $$14}' < $< > $@
tsumero-disproof.scat: $(RAW_DATA)
	awk '$$11==1{print $$13, $$14}' < $< > $@
tsumero-unknown.scat: $(RAW_DATA)
	awk '$$11==2{print $$13, $$14}' < $< > $@

## 証明木との関係
tsumero-proof-tree.scat: $(RAW_DATA)
	awk '$$11==0{print 1.0/sqrt(sqrt($$12)), $$13; print 1.0/sqrt(sqrt($$12)), -$$14}' < $< > $@
tsumero-disproof-tree.scat: $(RAW_DATA)
	awk '$$11==1{print -1.0/sqrt(sqrt($$12)), $$13; print -1.0/sqrt(sqrt($$12)), -$$14}' < $< > $@
escape-proof-tree.scat: $(RAW_DATA)
	awk '$$3==0{print 1.0/sqrt(sqrt($$4)), $$5; print 1.0/sqrt(sqrt($$4)), -$$6}' < $< > $@
escape-disproof-tree.scat: $(RAW_DATA)
	awk '$$3==1{print -1.0/sqrt(sqrt($$4)), $$5; print -1.0/sqrt(sqrt($$4)), -$$6}' < $< > $@


## - 詰まない木の大きさ $11==0 の時だけ収集
#disproof-log2.hist: pdp40k-r.txt
#	awk '$$6 > 1 {print log($$6)/log(2)}' $< | histogram.pl 1 > $@
#disproof.hist: pdp40k-r.txt
#	awk '$$6 > 1 {print $$6}' $< | histogram.pl 16 > $@
#disproof.eps: disproof-log2.hist
#	echo "set term postscript eps 22; set out '$@'; set format x '2^%g'; \
#	set xlabel 'size of trees'; \
#	set ylabel 'frequencies'; \
#	plot '$<' t 'histogram of size of disproof trees' w steps " | gnuplot 
## - 詰めろの木の大きさ $7>0 の時だけ収集
#tsumero-log2.hist: pdp40k-r.txt
#	awk '$$7 > 0 {print log($$7)/log(2)}' $< | histogram.pl 1 > $@
#tsumero.hist: pdp40k-r.txt
#	awk '$$7 > 0 {print $$7}' $< | histogram.pl 16 > $@
#tsumero.eps: tsumero-log2.hist
#	echo "set term postscript eps 22; set out '$@'; set format x '2^%g'; \
#	set xlabel 'size of trees'; \
#	set ylabel 'frequencies'; \
#	plot '$<' t 'histogram of size of proof trees' w steps " | gnuplot 

