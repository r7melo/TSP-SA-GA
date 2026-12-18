CC = gcc
CFLAGS = -Wall -Wextra -O2 -Iheads -fopenmp
LDFLAGS = -lm -fopenmp

COMMON = sources/logger.c sources/path.c sources/tour.c sources/tsp.c
GA_SRCS = sources/genetic_algorithm.c
SA_SRCS = sources/simulated_annealing.c

METHOD ?= 0

.PHONY: all sa sa-run ga ga-run sa-omp sa-omp-run ga-omp ga-omp-run

all: sa ga sa-omp ga-omp

sa:
	$(CC) $(CFLAGS) sa.c $(SA_SRCS) $(COMMON) -o sa.exe $(LDFLAGS)

sa-run:
	.\sa.exe -log < data\in\$(IN).tsp > data\out\$(IN)_sa.tsp.tour

ga:
	$(CC) $(CFLAGS) ga.c $(GA_SRCS) $(COMMON) -o ga.exe $(LDFLAGS)

ga-run:
	.\ga.exe -log -method $(M) < data\in\$(IN).tsp > data\out\$(IN)_ga_$(M).tsp.tour

sa-omp:
	$(CC) $(CFLAGS) sa_omp.c $(SA_SRCS) $(COMMON) -o sa_omp.exe $(LDFLAGS)

sa-omp-run:
	.\sa_omp.exe < data\in\$(IN).tsp > data\out\$(IN)_sa_omp.tsp.tour

ga-omp:
	$(CC) $(CFLAGS) ga_omp.c $(GA_SRCS) $(COMMON) -o ga_omp.exe $(LDFLAGS)

ga-omp-run:
	.\ga_omp.exe -method $(M) < data\in\$(IN).tsp > data\out\$(IN)_ga_omp_$(M).tsp.tour