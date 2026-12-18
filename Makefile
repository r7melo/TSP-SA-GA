CC = gcc
CFLAGS = -Wall -Wextra -O2 -Iheads
LDFLAGS = -lm

COMMON = sources/logger.c sources/path.c sources/tour.c sources/tsp.c
GA_SRCS = sources/genetic_algorithm.c sources/genetic_algorithm_ox.c sources/genetic_algorithm_cx.c sources/genetic_algorithm_pmx.c sources/genetic_algorithm_gnx.c

METHOD ?= 0

.PHONY: all sa sa-run ga ga-run

all: sa ga

sa:
	$(CC) $(CFLAGS) sa.c sources/simulated_annealing.c $(COMMON) -o sa.exe $(LDFLAGS)

sa-run:
	.\sa.exe -log < data\in\$(IN).tsp > data\out\$(IN)_sa.tsp.tour

ga:
	$(CC) $(CFLAGS) ga.c $(GA_SRCS) $(COMMON) -o ga.exe $(LDFLAGS)

ga-run:
	.\ga.exe -log -method $(M) < data\in\$(IN).tsp > data\out\$(IN)_ga_$(M).tsp.tour