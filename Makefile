CC = gcc
CFLAGS = -Wall -Wextra -O2 -Iheads
LDFLAGS = -lm

COMMON = sources/logger.c sources/path.c sources/tour.c sources/tsp.c
GA_SRCS = sources/genetic_algorithm.c

.PHONY: all sa sa-run ga-ox ga-ox-run ga-cx ga-cx-run ga-gnx ga-gnx-run ga-pmx ga-pmx-run

all: sa ga-ox ga-cx ga-gnx ga-pmx

sa:
	$(CC) $(CFLAGS) sa.c sources/simulated_annealing.c $(COMMON) -o sa.exe $(LDFLAGS)

sa-run:
	.\sa.exe -log < data\in\$(IN).tsp > data\out\$(IN).tsp.tour

ga-ox:
	$(CC) $(CFLAGS) ga_ox.c sources/genetic_algorithm_ox.c $(GA_SRCS) $(COMMON) -o ga-ox.exe $(LDFLAGS)

ga-ox-run:
	.\ga-ox.exe -log < data\in\$(IN).tsp > data\out\$(IN).tsp.tour

ga-cx:
	$(CC) $(CFLAGS) ga_cx.c sources/genetic_algorithm_cx.c $(GA_SRCS) $(COMMON) -o ga-cx.exe $(LDFLAGS)

ga-cx-run:
	.\ga-cx.exe -log < data\in\$(IN).tsp > data\out\$(IN).tsp.tour

ga-gnx:
	$(CC) $(CFLAGS) ga_gnx.c sources/genetic_algorithm_gnx.c $(GA_SRCS) $(COMMON) -o ga-gnx.exe $(LDFLAGS)

ga-gnx-run:
	.\ga-gnx.exe -log < data\in\$(IN).tsp > data\out\$(IN).tsp.tour

ga-pmx:
	$(CC) $(CFLAGS) ga_pmx.c sources/genetic_algorithm_pmx.c $(GA_SRCS) $(COMMON) -o ga-pmx.exe $(LDFLAGS)

ga-pmx-run:
	.\ga-pmx.exe -log < data\in\$(IN).tsp > data\out\$(IN).tsp.tour