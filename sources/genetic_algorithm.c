#include "genetic_algorithm.h"
#include <math.h>
#include "error.h"
#include <string.h>
#include "logger.h"
#include "rng.h"

#define FALSE 0
#define TRUE 1

POPULATION *ConstructPopulation(const TSP *tsp, size_t pop_size) {
    POPULATION *pop = malloc(sizeof(POPULATION));
    CHECK_ALLOC(pop);

    pop->pop_size = pop_size;
    pop->paths = malloc(pop_size * sizeof(PATH*));
    CHECK_ALLOC(pop->paths);

    for (size_t i = 0; i < pop_size; i++)
        pop->paths[i] = ConstructPath(tsp);

    return pop;
}

void DeconstructPopulation(POPULATION *population) {
    for (size_t i = 0; i < population->pop_size; i++) {
        DeconstructPath(population->paths[i]);
    }
    free(population->paths);
    free(population);
}

PATH *MutationInsert(PATH *path, uint64_t *rng) {
    size_t n = path->dimension;

    size_t curr_pos = (size_t)RngInt(rng, (int)n);
    size_t new_pos = (size_t)RngInt(rng, (int)(n - 1));
    if (new_pos >= curr_pos) new_pos++;

    int *nodes = path->nodes_index;

    size_t start, end;
    int shift;

    if (curr_pos > new_pos) {
        start = new_pos;
        end = curr_pos;
        shift = 1;
    } else {
        start = curr_pos;
        end = new_pos;
        shift = -1;
    }

    int moved = nodes[curr_pos];

    size_t src_offset = (shift == 1) ? start : start + 1;
    size_t dst_offset = (shift == 1) ? start + 1 : start;

    memmove(nodes + dst_offset, nodes + src_offset, (end - start) * sizeof(int));
    nodes[new_pos] = moved;

    return path;
}

PATH *MutationSwap(PATH *path, uint64_t *rng) {
    size_t n = path->dimension;

    // Sorteia i e j garantindo i != j
    size_t i = (size_t)RngInt(rng, (int)n);
    size_t j = (size_t)RngInt(rng, (int)(n - 1));
    if (j >= i) j++;

    int temp = path->nodes_index[i];
    path->nodes_index[i] = path->nodes_index[j];
    path->nodes_index[j] = temp;

    return path;
}

PATH *MutationRandom(PATH *path, uint64_t *rng) {
    if (RngInt(rng, 2) == 0) {
        return MutationInsert(path, rng);
    } else {
        return MutationSwap(path, rng);
    }
}

PATH *CrossoverOX(const PATH *parent1, const PATH *parent2, const float point1, const float point2) {
    size_t N = (size_t)parent1->dimension;

    size_t cut1 = (size_t)(point1 * N);
    size_t cut2 = (size_t)(point2 * N);

    PATH *child = PathCopyPartial(parent1, cut1, cut2);

    size_t jump = 0;
    for (size_t i = 0; i < N; i++) {
        size_t idx = (cut2 + i) % N;

        if (cut1 <= idx && idx < cut2)
            continue;

        int element;
        int element_is_valid = FALSE;

        while (!element_is_valid) {
            int idx_jump = (idx + jump) % N;
            element = parent2->nodes_index[idx_jump];
            element_is_valid = TRUE;

            for (size_t j = cut1; j < cut2; j++) {
                if (element == child->nodes_index[j]) {
                    element_is_valid = FALSE;
                    jump++;
                    break;
                }
            }
        }

        child->nodes_index[idx] = element;
    }

    return child;
}

PATH *CrossoverCX(const PATH *parent1, const PATH *parent2) {
    PATH *child = PathCopyVoid(parent1);

    size_t N = (size_t)parent1->dimension;
    memset(child->nodes_index, -1, N * sizeof(int));

    int *pos_edge_parent1 = malloc(N * sizeof(int));
    CHECK_ALLOC(pos_edge_parent1);
    for (size_t i = 0; i < N; i++)
        pos_edge_parent1[parent1->nodes_index[i]] = (int)i;

    size_t idx = 0;
    while (child->nodes_index[idx] == -1) {
        child->nodes_index[idx] = parent1->nodes_index[idx];
        idx = (size_t)pos_edge_parent1[parent2->nodes_index[idx]];
    }

    for (size_t i = 0; i < N; i++) {
        if (child->nodes_index[i] == -1)
            child->nodes_index[i] = parent2->nodes_index[i];
    }

    free(pos_edge_parent1);
    return child;
}

int is_present_in_array(int *array, size_t size, int value) {
    for (size_t i = 0; i < size; i++) {
        if (array[i] == value) {
            return TRUE;
        }
    }
    return FALSE;
}

PATH *CrossoverPMX(const PATH *parent1, const PATH *parent2, float point1, float point2) {
    size_t N = (size_t)parent1->dimension;
    size_t cut1 = (size_t)(point1 * N);
    size_t cut2 = (size_t)(point2 * N);

    PATH *child = PathCopyPartial(parent1, cut1, cut2);

    // Tabela de mapeamento
    size_t mapping_table[N];
    for (size_t i = 0; i < N; i++)
        mapping_table[parent1->nodes_index[i]] = parent2->nodes_index[i];

    // Preenche os genes restantes do filho
    for (size_t i = 0; i < N; i++) {
        if (cut1 <= i && i < cut2)
            continue;

        int gene = parent2->nodes_index[i];

        // Resolve conflitos usando a tabela de mapeamento
        while (is_present_in_array(child->nodes_index + cut1, cut2 - cut1, gene)) {
            gene = (int)mapping_table[gene];
        }

        child->nodes_index[i] = gene;
    }

    return child;
}

void fill_segment(
    PATH *child,
    const PATH *parent1,
    const PATH *parent2,
    const size_t *slices,
    const size_t *parent_segments,
    size_t num_segments,
    int *presents
) {
    for (size_t segment = 0; segment < num_segments; segment++) {
        size_t start = slices[segment * 2];
        size_t end = slices[segment * 2 + 1];

        const PATH *parent = (parent_segments[segment] == 0) ? parent1 : parent2;

        for (size_t i = start; i < end; i++) {
            if (child->nodes_index[i] != -1)
                continue;

            int gene = parent->nodes_index[i];

            if (!presents[gene]) {
                child->nodes_index[i] = gene;
                presents[gene] = 1;
            }
        }
    }
}

PATH *CrossoverGNX(const PATH *parent1, const PATH *parent2, float *points, size_t num_points, uint64_t *rng) {
    size_t N = parent1->dimension;
    size_t num_segments = num_points + 1;

    // Define pontos de corte
    size_t cuts[num_points + 2];
    cuts[0] = 0;
    cuts[num_points + 1] = N;
    for (size_t i = 1; i <= num_points; i++)
        cuts[i] = (size_t)(points[i - 1] * N);

    // Define as fatias de cortes
    size_t *slices = malloc(2 * num_segments * sizeof(size_t));
    CHECK_ALLOC(slices);
    for (size_t i = 0; i < num_segments; i++) {
        slices[i * 2] = cuts[i];
        slices[i * 2 + 1] = cuts[i + 1];
    }

    // Define o segmento de cada fase
    size_t *parent_segments_step_1 = malloc(num_segments * sizeof(size_t));
    CHECK_ALLOC(parent_segments_step_1);
    size_t *parent_segments_step_2 = malloc(num_segments * sizeof(size_t));
    CHECK_ALLOC(parent_segments_step_2);

    for (size_t i = 0; i < num_segments; i++) {
        int rand_val = RngInt(rng, 2);
        parent_segments_step_1[i] = (size_t)rand_val;
        parent_segments_step_2[i] = (size_t)(1 - rand_val);
    }

    // Montando o filho
    PATH *child = PathCopyVoid(parent1);
    memset(child->nodes_index, -1, N * sizeof(int));

    int *presents = calloc(N, sizeof(int));
    CHECK_ALLOC(presents);

    // Fase 1: Transferência direta dos segmentos
    fill_segment(child, parent1, parent2, slices, parent_segments_step_1, num_segments, presents);

    // Fase 2: Segmentos alternativos por lacunas
    fill_segment(child, parent1, parent2, slices, parent_segments_step_2, num_segments, presents);

    // Fase 3: Reparo aleatório das lacunas
    int elements_to_fill[N];
    size_t fill_count = 0;
    for (size_t gene = 0; gene < N; gene++) {
        if (presents[gene] == 0)
            elements_to_fill[fill_count++] = (int)gene;
    }

    if (fill_count > 0) {
        for (size_t i = fill_count - 1; i > 0; i--) {
            size_t r = (size_t)RngInt(rng, (int)(i + 1));
            int temp = elements_to_fill[i];
            elements_to_fill[i] = elements_to_fill[r];
            elements_to_fill[r] = temp;
        }

        size_t idx_fill = 0;
        for (size_t i = 0; i < N; i++) {
            if (child->nodes_index[i] == -1)
                child->nodes_index[i] = elements_to_fill[idx_fill++];
        }
    }

    free(slices);
    free(parent_segments_step_1);
    free(parent_segments_step_2);
    free(presents);

    return child;
}

PATH *GeneticAlgorithm(
    const TSP *tsp,
    size_t pop_size,
    size_t epochs,
    float cut1,
    float cut2,
    float *points,
    size_t num_points,
    uint64_t *rng
) {
    POPULATION *pop = ConstructPopulation(tsp, pop_size);
    PATH *best_path = pop->paths[0];

    for (size_t epoch = 0; epoch < epochs; epoch++) {
        int qtd_x_bons = 0;
        int qtd_trocas_boas = 0;

        for (size_t idx = 0; idx < pop_size; idx++) {
            size_t i1 = (size_t)RngInt(rng, (int)pop_size);
            size_t i2 = (size_t)RngInt(rng, (int)(pop_size - 1));
            if (i2 >= i1) i2++;

            PATH *parent1 = pop->paths[i1];
            PATH *parent2 = pop->paths[i2];
            PATH *child = NULL;

            // Metodo de cruzamento
            switch (GetMethod()) {
                case METHOD_OX:
                    child = CrossoverOX(parent1, parent2, cut1, cut2);
                    break;

                case METHOD_CX:
                    child = CrossoverCX(parent1, parent2);
                    break;

                case METHOD_PMX:
                    child = CrossoverPMX(parent1, parent2, cut1, cut2);
                    break;

                case METHOD_GNX:
                    child = CrossoverGNX(parent1, parent2, points, num_points, rng);
                    break;

                default:
                    if (parent1->total_weight < parent2->total_weight)
                        child = PathCopy(parent1);
                    else
                        child = PathCopy(parent2);
                    break;
            }

            // Taxa de mutação
            const int mutation_rate = 10;
            if (RngInt(rng, 100) < mutation_rate)
                child = MutationRandom(child, rng);

            child->total_weight = CalculatePathTotalDist(tsp, child);

            // Estudo sobre o ORDER CROSSOVER
            if (parent1->total_weight + parent2->total_weight > child->total_weight * 2) qtd_x_bons++;

            PATH *current_path = pop->paths[idx];
            if (child->total_weight < current_path->total_weight) {
                DeconstructPath(current_path);
                pop->paths[idx] = child;
                qtd_trocas_boas++;
            } else {
                DeconstructPath(child);
            }

            if (pop->paths[idx]->total_weight < best_path->total_weight)
                best_path = pop->paths[idx];
        }

        PrintLog("%-5zu | Cruzamentos: %3d | Trocas: %3d | Melhor: %6d \n", epoch + 1, qtd_x_bons, qtd_trocas_boas, best_path->total_weight);
    }

    best_path = PathCopy(best_path);
    DeconstructPopulation(pop);
    return best_path;
}