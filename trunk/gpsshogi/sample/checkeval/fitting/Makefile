LEARN_POSITIONS = positions.txt
LEARN_INSTANCES = instances.txt

LEARN_PDP = ../pdp2057-40k-200k.txt

VALIDATION_POSITIONS = positions-v.txt
VALIDATION_INSTANCES = instances-v.txt
VALIDATION_PDP = ../pdp2056-200k.txt

positions: $(LEARN_POSITIONS) $(VALIDATION_POSITIONS)
instances: $(LEARN_INSTANCES) $(VALIDATION_INSTANCES)

$(LEARN_POSITIONS):
	../tools/extract.pl $(LEARN_PDP) > $@
$(LEARN_INSTANCES): $(LEARN_POSITIONS)
	../analyzerecord -k ../../../data/kisen/01.kif < $< > $@
$(VALIDATION_POSITIONS):
	../tools/extract.pl $(VALIDATION_PDP) > $@
$(VALIDATION_INSTANCES): $(VALIDATION_POSITIONS)
	../analyzerecord -k ../../../data/kisen/01.kif < $< > $@

weights.txt: positions instances
	../learn
validate.scat: positions instances
	../learn -V -I $(LEARN_INSTANCES) -P $(LEARN_POSITIONS) > $@

clean:
	rm $(POSITIONS) $(INSTANCES)
