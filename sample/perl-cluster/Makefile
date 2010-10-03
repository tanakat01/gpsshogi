MODULES = module/StopWatch.pm module/CsaBoard.pm module/UsiPosition.pm \
  module/UsiEngine.pm module/TreeNode.pm module/TreeSearch.pm
usi.pl: $(MODULES) bin/usi.pl
	-rm $@
	(echo "#!/usr/bin/perl -w"; echo "use threads;"; \
	 cat $(MODULES); echo "package main;"; cat bin/usi.pl) \
	  | grep -v 'use module::' > $@
	chmod a+x $@
