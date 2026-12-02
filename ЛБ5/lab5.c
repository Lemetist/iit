#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum { ROWS = 15, COLS = 9, CELLS = ROWS * COLS, CELL = 32 };
static const int dr[] = {1, 0, -1, 0}, dc[] = {0, 1, 0, -1};

static int neighbor(int p, int d) {
    int r = p / COLS + dr[d], c = p % COLS + dc[d];
    return r >= 0 && r < ROWS && c >= 0 && c < COLS ? r * COLS + c : -1;
}

/* path содержит маршрут в обратном порядке: от выхода ко входу. */
static int shortest(const int maze[], int path[]) {
    int dist[CELLS], queue[CELLS], head = 0, tail = 0;
    for (int i = 0; i < CELLS; ++i) dist[i] = -1;
    queue[tail++] = 0;
    dist[0] = 0;
    while (head < tail) {
        int p = queue[head++];
        if (p == CELLS - 1) break;
        for (int d = 0; d < 4; ++d) {
            int q = neighbor(p, d);
            if (q >= 0 && !maze[q] && dist[q] < 0) {
                dist[q] = dist[p] + 1;
                queue[tail++] = q;
            }
        }
    }
    int p = CELLS - 1, length = dist[p];
    if (length < 0) return -1;
    for (int k = 0; k <= length; ++k) {
        path[k] = p;
        if (p == 0) break;
        for (int d = 0; d < 4; ++d) {
            int q = neighbor(p, d);
            if (q >= 0 && dist[q] == dist[p] - 1) {
                p = q;
                break;
            }
        }
    }
    return length;
}

static bool draw(const int maze[], const int path[], int length) {
    FILE *out = fopen("maze.svg", "w");
    if (!out) return false;
    fprintf(out, "<svg xmlns='http://www.w3.org/2000/svg' width='%d' height='%d'>\n",
            COLS * CELL + 1, ROWS * CELL + 1);
    for (int p = 0; p < CELLS; ++p) {
        fprintf(out, "<rect x='%d' y='%d' width='32' height='32' "
                "fill='%s' stroke='#999'/>\n",
                p % COLS * CELL, p / COLS * CELL, maze[p] ? "#333" : "white");
    }
    if (length >= 0) {
        fputs("<polyline fill='none' stroke='#1265bd' stroke-width='4' points='", out);
        for (int k = length; k >= 0; --k)
            fprintf(out, "%d,%d ", path[k] % COLS * CELL + CELL / 2,
                    path[k] / COLS * CELL + CELL / 2);
        fputs("'/>\n", out);
    }
    for (int p = 0; p < CELLS; p += CELLS - 1) {
        int x = p % COLS * CELL + CELL / 2, y = p / COLS * CELL + CELL / 2;
        fprintf(out, "<circle cx='%d' cy='%d' r='9' fill='#13704a'/>"
                "<text x='%d' y='%d' fill='white' text-anchor='middle'>%c</text>\n",
                x, y, x, y + 5, p ? 'F' : 'S');
    }
    fputs("</svg>\n", out);
    bool ok = !ferror(out);
    return fclose(out) == 0 && ok;
}

static int test(void) {
    int maze[CELLS] = {0}, path[CELLS];
    if (shortest(maze, path) != 22) return 1;
    for (int c = 0; c < COLS; ++c) maze[COLS + c] = 1;
    if (shortest(maze, path) != -1) return 1;
    for (int p = 0; p < CELLS; ++p) maze[p] = 1;
    int expected[33], count = 0;
    for (int r = 0; r <= 10; ++r) expected[count++] = r * COLS;
    for (int c = 1; c <= 4; ++c) expected[count++] = 10 * COLS + c;
    for (int r = 9; r >= 5; --r) expected[count++] = r * COLS + 4;
    for (int c = 5; c < COLS; ++c) expected[count++] = 5 * COLS + c;
    for (int r = 6; r < ROWS; ++r) expected[count++] = r * COLS + COLS - 1;
    for (int i = 0; i < count; ++i) maze[expected[i]] = 0;
    if (shortest(maze, path) != 32) return 1;
    for (int i = 0; i < count; ++i)
        if (path[i] != expected[count - 1 - i]) return 1;
    puts("Контрольные тесты пройдены: 22 шага, пути нет, 32 шага.");
    return 0;
}

int main(int argc, char **argv) {
    unsigned seed = (unsigned)time(NULL);
    bool file_only = false;
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--test") == 0) return test();
        if (strcmp(argv[i], "--file-only") == 0) file_only = true;
        else if (strcmp(argv[i], "--seed") == 0 && i + 1 < argc) {
            char *end;
            const char *arg = argv[++i];
            unsigned long value = strtoul(arg, &end, 10);
            if (end == arg || *end || value != (unsigned)value) return 2;
            seed = (unsigned)value;
        } else return 2;
    }
    srand(seed);
    int maze[CELLS], path[CELLS];
    for (int i = 0; i < CELLS; ++i)
        maze[i] = rand() / (RAND_MAX + 1.0) < 0.24;
    maze[0] = maze[CELLS - 1] = 0;
    int length = shortest(maze, path);
    if (length < 0) puts("Пути нет");
    else printf("Длина пути: %d\n", length);
    if (!draw(maze, path, length)) {
        fputs("Не удалось сохранить maze.svg\n", stderr);
        return 1;
    }
    if (!file_only && system("xdg-open ./maze.svg") != 0)
        puts("Лабиринт сохранён в maze.svg.");
    return 0;
}
