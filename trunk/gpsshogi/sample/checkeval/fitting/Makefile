POSITIONS = positions.txt
INSTANCES = instances.txt

LEARN_POSITIONS = $(POSITIONS:.txt=)-l.txt
LEARN_INSTANCES = $(INSTANCES:.txt=)-l.txt

LEARN_PDP = ../pdp2057-40k-200k.txt

VALIDATION_POSITIONS = $(POSITIONS:.txt=)-v.txt
VALIDATION_INSTANCES = $(INSTANCES:.txt=)-v.txt
#VALIDATION_PDP = ../pdp2056-200k.txt

positions: $(LEARN_POSITIONS) # $(VALIDATION_POSITIONS)
#instances: $(LEARN_INSTANCES) # $(VALIDATION_INSTANCES)

$(POSITIONS):
	../tools/extract.pl $(LEARN_PDP) > $@
$(LEARN_POSITIONS): $(POSITIONS) $(INSTANCES)
	../tools/shuffle.pl $(POSITIONS:.txt=) $(INSTANCES:.txt=)
$(INSTANCES): $(POSITIONS)
	../analyzerecord -k ../../../data/kisen/01.kif < $< > $@

proof-weights.txt: $(LEARN_POSITIONS)
	../learn -M p -w $@
proof-validate.scat: $(LEARN_POSITIONS)
	../learn -M p -w proof-weights.txt -V -I $(VALIDATION_INSTANCES) \
	   -P $(VALIDATION_POSITIONS) > $@

disproof-weights.txt: $(LEARN_POSITIONS)
	../learn -M d -w $@
disproof-validate.scat: $(LEARN_POSITIONS)
	../learn -M d -w disproof-weights.txt -V -I $(VALIDATION_INSTANCES) \
	   -P $(VALIDATION_POSITIONS) > $@

clean:
	rm $(POSITIONS) $(INSTANCES)
