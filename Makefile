CC = gcc
CFLAGS = -Wall -Wextra -O2 -Iheads
LDFLAGS = -lm

COMMON = sources/logger.c sources/path.c sources/tour.c sources/tsp.c

.PHONY: all sa ga

all: sa ga

sa:
	$(CC) $(CFLAGS) sa.c sources/simulated_annealing.c $(COMMON) -o sa.exe $(LDFLAGS)

ga:
	$(CC) $(CFLAGS) ga.c sources/genetic_algorithm.c $(COMMON) -o ga.exe $(LDFLAGS)

sa-run:
	.\sa.exe -log < data\in\$(IN).tsp > data\out\$(IN).tsp.tour

ga-run:
	.\ga.exe -log < data\in\$(IN).tsp > data\out\$(IN).tsp.tour