POSITIONS = positions.txt
INSTANCES = instances.txt

LEARN_POSITIONS = $(POSITIONS:.txt=)-l.txt
LEARN_INSTANCES = $(INSTANCES:.txt=)-l.txt

LEARN_PDP = ../pdp40k-20.txt

VALIDATION_POSITIONS = $(POSITIONS:.txt=)-v.txt
VALIDATION_INSTANCES = $(INSTANCES:.txt=)-v.txt

KIF_FILE = ../../../data/kisen/01.kif

positions: $(LEARN_POSITIONS) # $(VALIDATION_POSITIONS)

$(POSITIONS): $(LEARN_PDP)
	../tools/extract.pl $(LEARN_PDP) > $@
$(LEARN_POSITIONS): $(POSITIONS) $(INSTANCES)
	../tools/shuffle.pl $(POSITIONS:.txt=) $(INSTANCES:.txt=)
$(INSTANCES): $(POSITIONS)
	../analyzerecord -k $(KIF_FILE) < $< > $@

proof-weights.txt: $(LEARN_POSITIONS)
	../learn -M p -w $@
proof-validate.scat: $(LEARN_POSITIONS)
	../learn -M p -w proof-weights.txt -V -I $(VALIDATION_INSTANCES) \
	   -P $(VALIDATION_POSITIONS) > $@
proof-validate-l.scat:
	../learn -M p -w proof-weights.txt -V -I instances-l.txt -P positions-l.txt > proof-validate-l.scat

disproof-weights.txt: $(LEARN_POSITIONS)
	../learn -M d -w $@
disproof-validate.scat: $(LEARN_POSITIONS)
	../learn -M d -w disproof-weights.txt -V -I $(VALIDATION_INSTANCES) \
	   -P $(VALIDATION_POSITIONS) > $@
disproof-validate-l.scat:
	../learn -M d -w disproof-weights.txt -V -I instances-l.txt -P positions-l.txt > disproof-validate-l.scat

clean:
	rm $(POSITIONS) $(INSTANCES)

### 検証用
validation-null-null.txt:
	../evalpositions -o $@ -P -k $(KIF_FILE) < $(VALIDATION_POSITIONS)
validation-null-piece.txt:
	../evalpositions -o $@ -k $(KIF_FILE) < $(VALIDATION_POSITIONS)
validation-pd-null.txt:
	../evalpositions -o $@ -P -k $(KIF_FILE) -p proof-weights.txt -d disproof-weights.txt < $(VALIDATION_POSITIONS)
validation-pd-piece.txt:
	../evalpositions -o $@ -k $(KIF_FILE) -p proof-weights.txt -d disproof-weights.txt < $(VALIDATION_POSITIONS)

### 集計
# *.scat 作成
#  ../tools/validation_summary.pl validation-*.txt  
# グラフ描画
# ../tools/scatter.sh validation-proof+null-null+pd-null.scat   proven null+null ev+null
# ../tools/scatter.sh validation-proof+null-piece+pd-piece.scat proven null+cost ev+cost
# ../tools/scatter.sh validation-disproof+null-null+pd-null.scat   disproven null+null ev+null
# ../tools/scatter.sh validation-disproof+null-piece+pd-piece.scat disproven null+cost ev+cost
