#pragma once

#include "path.h"

typedef struct {
    PATH **paths;
    size_t pop_size;
} POPULATION;

POPULATION *ConstructPopulation(const TSP *tsp, size_t pop_size);
void DeconstructPopulation(POPULATION *population);

PATH *MutationInsert(PATH *path);
PATH *MutationSwap(PATH *path);
PATH *MutationRandom(PATH *path);

PATH *CrossoverOX(const PATH *parent1, const PATH *parent2, const float point1, const float point2);
PATH *CrossoverCX(const PATH *parent1, const PATH *parent2);
PATH *CrossoverPMX(const PATH *parent1, const PATH *parent2, float point1, float point2);
PATH *CrossoverGNX(const PATH *parent1, const PATH *parent2, float *points, size_t num_points);
PATH *GeneticAlgorithm(const TSP *tsp, size_t pop_size, size_t epochs, float cut1, float cut2, float *points, size_t num_points);