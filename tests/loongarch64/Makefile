TOP = ../..
include $(TOP)/Makefile
SRC = $(TOPSRC)/tests/loongarch64
VPATH = $(SRC)

TESTS = $(patsubst %.c,%.test,$(sort $(notdir $(wildcard $(SRC)/*.c))))

SKIP =
SKIP += stage2_struct_abi.test
SKIP += stage3_varargs.test
SKIP += stage4_relocations.test
SKIP += stage5_frontend_runtime.test

FLAGS =
FILTER = 2>&1 | sed -e 's,$(SRC)/,,g'

all test: $(filter-out $(SKIP),$(TESTS))
	@$(MAKE) clean --no-print-directory -s

%.test: %.c %.expect
	@echo Test: loongarch64/$*...
	@$(TCC) $(FLAGS) -run $< $(FILTER) >$*.output 2>&1 || true
	@diff -Nbu $(filter %.expect,$^) $*.output
	@rm -f $*.output

clean:
	rm -f *.output *.exe *.so *.o

