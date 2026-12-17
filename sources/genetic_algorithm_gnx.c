#include "genetic_algorithm_gnx.h"
#include "genetic_algorithm.h"
#include <stdlib.h> 
#include "logger.h"

PATH *GeneticAlgorithmGNX(
    const TSP *tsp,
    size_t pop_size,
    size_t epochs,
    float *points,
    size_t num_points
) {

    POPULATION *pop = ConstructPopulation(tsp, pop_size);
    PATH *best_path = pop->paths[0];

    for (size_t epoch = 0; epoch < epochs; epoch++)
    {
        int qtd_x_bons = 0;
        int qtd_trocas_boas = 0;    
        
        for (size_t idx = 0; idx < pop_size; idx++)
        {
            size_t i1 = rand() % pop_size;
            size_t i2 = rand() % (pop_size - 1);
            if (i2 >= i1) i2++;

            PATH *parent1 = pop->paths[i1];
            PATH *parent2 = pop->paths[i2];

            PATH *child = CrossoverGNX(parent1, parent2, points, num_points);
            
            if (rand() % 100 < 80)
                child = MutationRandom(child);
            
            child->total_weight = CalculatePathTotalDist(tsp, child);

            // Estudo sobre o ORDER CROSSOVER
            if(parent1->total_weight + parent2->total_weight > child->total_weight * 2) qtd_x_bons++;
            
            PATH *current_path = pop->paths[idx];
            if (child->total_weight < current_path->total_weight)
            {
                DeconstructPath(current_path);
                pop->paths[idx] = child;

                qtd_trocas_boas++;
            }
            else {
                DeconstructPath(child);
            }

            if (pop->paths[idx]->total_weight < best_path->total_weight)
                best_path = pop->paths[idx];
        }

        PrintLog("%-5zu | Cruzamentos: %3d | Trocas: %3d | Melhor: %6d \n", epoch+1, qtd_x_bons, qtd_trocas_boas, best_path->total_weight);
    }
    
    best_path = PathCopy(best_path);
    DeconstructPopulation(pop);
    return best_path;
}