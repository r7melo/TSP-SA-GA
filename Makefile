CC = gcc
CFLAGS = -Wall -Wextra -O2 -Iheads -Ilib/libseqopt/include -fopenmp
LDFLAGS = -lm -fopenmp

COMMON = sources/logger.c sources/tour.c sources/tsp.c
SEQOPT = lib/libseqopt/src/rng.c lib/libseqopt/src/operators.c

.PHONY: all sa sa-run ga ga-run

all: sa ga

sa:
	$(CC) $(CFLAGS) simulated_annealing.c $(SEQOPT) lib/libseqopt/src/sa.c $(COMMON) -o simulated_annealing.exe $(LDFLAGS)

sa-run:
	.\simulated_annealing.exe -log < data\in\$(IN).tsp > data\out\$(IN)_sa.tsp.tour

ga:
	$(CC) $(CFLAGS) genetic_algorithm.c $(SEQOPT) lib/libseqopt/src/ga.c $(COMMON) -o genetic_algorithm.exe $(LDFLAGS)

ga-run:
	.\genetic_algorithm.exe -log < data\in\$(IN).tsp > data\out\$(IN)_ga.tsp.tour