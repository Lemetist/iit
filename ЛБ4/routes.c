#include <stdio.h>
#include <string.h>

#define N 8
#define INF 1000000000

int graph[N][N];
int dist[N][N], next[N][N];

int path[N + 1], used[N];
int bestPath[N * N + 1], bestSize;
int minCost = INF;
int cycles = 0, checked = 0;

void initGraph() {
  int roads[12][3] = {{1, 2, 7}, {1, 6, 1}, {2, 8, 6}, {2, 3, 6},
                      {2, 5, 2}, {3, 4, 5}, {3, 6, 4}, {4, 5, 2},
                      {5, 6, 6}, {5, 8, 3}, {6, 7, 4}, {7, 8, 5}};

  for (int i = 0; i < 12; i++) {
    int a = roads[i][0] - 1;
    int b = roads[i][1] - 1;
    int w = roads[i][2];

    graph[a][b] = w;
    graph[b][a] = w;
  }
}

void printGraph() {
  printf("Матрица весов:\n");

  for (int i = 0; i < N; i++) {
    for (int j = 0; j < N; j++) {
      if (i != j && graph[i][j] == 0)
        printf(". ");
      else
        printf("%d ", graph[i][j]);
    }
    printf("\n");
  }
}

void floyd() {
  for (int i = 0; i < N; i++) {
    for (int j = 0; j < N; j++) {
      dist[i][j] = (i == j) ? 0 : (graph[i][j] ? graph[i][j] : INF);

      next[i][j] = graph[i][j] ? j : -1;
    }
  }

  for (int k = 0; k < N; k++) {
    for (int i = 0; i < N; i++) {
      for (int j = 0; j < N; j++) {
        if (dist[i][k] + dist[k][j] < dist[i][j]) {
          dist[i][j] = dist[i][k] + dist[k][j];
          next[i][j] = next[i][k];
        }
      }
    }
  }
}

void printPath(int p[], int size) {
  for (int i = 0; i < size; i++) {
    if (i > 0)
      printf(" -> ");
    printf("%d", p[i] + 1);
  }
}

void findCycles(int city, int count, int cost) {
  if (count == N) {
    if (graph[city][0] == 0)
      return;

    cycles++;
    path[N] = 0;

    printf("%d) ", cycles);
    printPath(path, N + 1);
    printf("; стоимость = %d\n", cost + graph[city][0]);
    return;
  }

  for (int i = 1; i < N; i++) {
    if (!used[i] && graph[city][i] > 0) {
      used[i] = 1;
      path[count] = i;

      findCycles(i, count + 1, cost + graph[city][i]);

      used[i] = 0;
    }
  }
}

void findBest(int city, int count, int cost, int route[], int size,
              FILE *file) {

  if (count == N) {
    checked++;

    int total = cost + dist[city][0];

    int full[N * N + 1];
    memcpy(full, route, size * sizeof(int));
    int len = size;

    int current = city;
    while (current != 0) {
      current = next[current][0];
      full[len++] = current;
    }

    fprintf(file, "%d,", checked);

    for (int i = 0; i < N; i++)
      fprintf(file, "%d->", path[i] + 1);
    fprintf(file, "1,%d,", total);

    for (int i = 0; i < len; i++)
      fprintf(file, "%d%s", full[i] + 1, i == len - 1 ? "\n" : "->");

    if (total < minCost) {
      minCost = total;
      bestSize = len;
      memcpy(bestPath, full, len * sizeof(int));
    }
    return;
  }

  for (int i = 1; i < N; i++) {
    if (!used[i]) {
      used[i] = 1;
      path[count] = i;

      int full[N * N + 1];
      memcpy(full, route, size * sizeof(int));
      int len = size;

      int current = city;
      while (current != i) {
        current = next[current][i];
        full[len++] = current;
      }

      findBest(i, count + 1, cost + dist[city][i], full, len, file);

      used[i] = 0;
    }
  }
}

int main() {
  initGraph();
  printGraph();

  path[0] = 0;
  used[0] = 1;

  printf("\nМаршруты без повторений:\n");
  findCycles(0, 1, 0);

  if (cycles == 0)
    printf("Гамильтоновых циклов нет\n");

  memset(used, 0, sizeof(used));
  used[0] = 1;

  floyd();

  FILE *file = fopen("all_routes.csv", "w");
  if (file == NULL) {
    printf("Ошибка создания файла\n");
    return 1;
  }

  fprintf(file, "number,visit_order,cost,actual_route\n");

  int start[] = {0};
  findBest(0, 1, 0, start, 1, file);

  fclose(file);

  printf("\nПроверено маршрутов: %d\n", checked);

  printf("Оптимальный маршрут: ");
  printPath(bestPath, bestSize);

  printf("\nМинимальная стоимость: %d\n", minCost);
  printf("Все маршруты сохранены в all_routes.csv\n");

  return 0;
}
