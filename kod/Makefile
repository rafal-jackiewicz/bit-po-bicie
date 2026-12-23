# Buduje bibliotekę wspólną i przykłady wszystkich rozdziałów (Dodatek D).
#   make            – wszystko
#   make r13        – jeden katalog
#   make czysto     – usuń wyniki budowania
KATALOGI := wspolne $(sort $(wildcard r[0-9][0-9]) $(wildcard d[A-Z]))

.PHONY: all czysto $(KATALOGI)
all: $(KATALOGI)

$(KATALOGI):
	$(MAKE) -C $@

czysto:
	for k in $(KATALOGI); do $(MAKE) -C $$k czysto || exit 1; done
