FROM gcc:13-bookworm

WORKDIR /app

COPY . .

RUN mkdir -p bin data/out && \
    sed -i 's/\r$//' scripts/benchmark.sh && \
    chmod +x scripts/benchmark.sh && \
    gcc -O3 -Iheads sa.c sources/simulated_annealing.c sources/logger.c sources/path.c sources/tour.c sources/tsp.c -lm -o bin/sa && \
    gcc -O3 -Iheads ga_ox.c sources/genetic_algorithm_ox.c sources/genetic_algorithm.c sources/logger.c sources/path.c sources/tour.c sources/tsp.c -lm -o bin/ga-ox && \
    gcc -O3 -Iheads ga_cx.c sources/genetic_algorithm_cx.c sources/genetic_algorithm.c sources/logger.c sources/path.c sources/tour.c sources/tsp.c -lm -o bin/ga-cx && \
    gcc -O3 -Iheads ga_gnx.c sources/genetic_algorithm_gnx.c sources/genetic_algorithm.c sources/logger.c sources/path.c sources/tour.c sources/tsp.c -lm -o bin/ga-gnx && \
    gcc -O3 -Iheads ga_pmx.c sources/genetic_algorithm_pmx.c sources/genetic_algorithm.c sources/logger.c sources/path.c sources/tour.c sources/tsp.c -lm -o bin/ga-pmx

CMD ["bash", "scripts/benchmark.sh"]