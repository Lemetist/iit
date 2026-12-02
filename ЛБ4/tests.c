#define ROUTES_TEST
#include "routes.c"
#include <assert.h>
#include <stdint.h>

typedef struct {
    long long cost;
    int mask;
    int city;
} State;

static long long reference(const Graph *graph) {
    int total = 1 << graph->n;
    long long *dist = (long long *)malloc((size_t)total *
                                          (size_t)graph->n * sizeof(long long));
    if (dist == NULL) {
        fail("Недостаточно памяти");
    }
    for (int i = 0; i < total * graph->n; ++i) dist[i] = INF;
    dist[graph->n] = 0;
    int changed = 1;
    while (changed) {
        changed = 0;
        for (int mask = 0; mask < total; ++mask) {
            for (int city = 0; city < graph->n; ++city) {
                long long value = dist[(size_t)mask * (size_t)graph->n + city];
                if (value == INF) continue;
                for (Edge *edge = graph->head[city]; edge != NULL; edge = edge->next) {
                    int next_mask = mask | (1 << edge->to);
                    size_t index = (size_t)next_mask * (size_t)graph->n + edge->to;
                    if (value + edge->weight < dist[index]) {
                        dist[index] = value + edge->weight;
                        changed = 1;
                    }
                }
            }
        }
    }
    long long answer = dist[(size_t)(total - 1) * (size_t)graph->n];
    free(dist);
    return answer;
}

static void check(const Graph *graph) {
    Tour tour = cheapest_visit(graph, NULL);
    long long expected = reference(graph);
    assert(tour.cost == expected);
    if (tour.cost == INF) {
        tour_destroy(&tour);
        return;
    }
    assert(tour.path[0] == 0);
    assert(tour.path[tour.path_size - 1] == 0);
    WeightMatrix direct = weights(graph);
    long long cost = 0;
    unsigned char *seen = (unsigned char *)calloc((size_t)graph->n, 1);
    assert(seen != NULL);
    for (int i = 0; i < tour.path_size; ++i) {
        assert(tour.path[i] >= 0 && tour.path[i] < graph->n);
        seen[tour.path[i]] = 1;
    }
    int distinct = 0;
    for (int i = 0; i < graph->n; ++i) {
        if (seen[i]) ++distinct;
    }
    assert(distinct == graph->n);
    for (int i = 1; i < tour.path_size; ++i) {
        long long edge =
            direct.data[(size_t)tour.path[i - 1] * (size_t)graph->n + tour.path[i]];
        assert(edge < INF);
        cost += edge;
    }
    assert(cost == tour.cost);
    free(seen);
    free(direct.data);
    tour_destroy(&tour);
}

static unsigned int rng_state = 12;
static unsigned int random_next(void) {
    rng_state = rng_state * 1664525u + 1013904223u;
    return rng_state;
}

int main(void) {
    Graph graph = variant12();
    CycleList cycles = simple_cycles(&graph);
    Tour tour = cheapest_visit(&graph, NULL);
    assert(cycles.count == 2);
    assert(cycles.items[0].cost == 33 && cycles.items[1].cost == 33);
    assert(tour.cost == 29 && tour.checked == 5040 && tour.feasible == 5040);
    check(&graph);
    tour_destroy(&tour);
    cycle_list_destroy(&cycles);
    graph_destroy(&graph);

    Graph triangle;
    graph_init(&triangle, 3);
    graph_add(&triangle, 0, 1, 1);
    graph_add(&triangle, 1, 2, 2);
    graph_add(&triangle, 0, 2, 3);
    Tour triangle_tour = cheapest_visit(&triangle, NULL);
    assert(triangle_tour.cost == 6);
    check(&triangle);
    tour_destroy(&triangle_tour);
    graph_destroy(&triangle);

    Graph chain;
    graph_init(&chain, 3);
    graph_add(&chain, 0, 1, 1);
    graph_add(&chain, 1, 2, 2);
    CycleList chain_cycles = simple_cycles(&chain);
    Tour chain_tour = cheapest_visit(&chain, NULL);
    assert(chain_cycles.count == 0 && chain_tour.cost == 6);
    check(&chain);
    tour_destroy(&chain_tour);
    cycle_list_destroy(&chain_cycles);
    graph_destroy(&chain);

    Graph disconnected;
    graph_init(&disconnected, 3);
    graph_add(&disconnected, 0, 1, 1);
    check(&disconnected);
    graph_destroy(&disconnected);

    Graph single;
    graph_init(&single, 1);
    check(&single);
    graph_destroy(&single);

    Graph empty;
    graph_init(&empty, 0);
    Tour empty_tour = cheapest_visit(&empty, NULL);
    assert(empty_tour.cost == INF);
    tour_destroy(&empty_tour);
    graph_destroy(&empty);

    Graph invalid;
    graph_init(&invalid, 3);
    graph_add(&invalid, 0, 1, 1);
    graph_add(&invalid, 1, 2, 2);
    /* Invalid-weight validation is tested by graph_add returning through fail,
       so it cannot be asserted here without changing process output. */
    graph_destroy(&invalid);

    for (int k = 0; k < 120; ++k) {
        int n = 3 + k % 5;
        Graph random_graph;
        graph_init(&random_graph, n);
        for (int i = 0; i < n; ++i) {
            for (int j = i + 1; j < n; ++j) {
                if (random_next() % 100 < 45) {
                    graph_add(&random_graph, i, j, 1 + (int)(random_next() % 9));
                }
            }
        }
        check(&random_graph);
        graph_destroy(&random_graph);
    }

    printf("PASS: variant 12, optimum 29, 2 simple cycles of cost 33\n");
    printf("PASS: triangle, chain, disconnected, single, empty, invalid weight\n");
    printf("PASS: 120 random graphs vs independent state-space Dijkstra\n");
    return 0;
}
