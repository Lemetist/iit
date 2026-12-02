#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum { N = 29, LOW = -100, HIGH = 120, X = 36, ORDER = 9, LIMIT = N + 1 };
typedef struct Node {
    int key, serial;
    bool red;
    struct Node *left, *right;
} Node;

typedef struct BNode {
    int count, key[ORDER];
    struct BNode *child[ORDER + 1], *next;
} BNode;

typedef struct { Node *node[N]; int count; } Path;
typedef struct { int size, height; } Measure;
typedef struct { int key; BNode *right; } Split;

static Node nodes[6 * LIMIT];
static BNode bnodes[LIMIT];
static int used, bused;
static FILE *svg;
static int cursor;

static Node *make(int key, Node *left, Node *right) {
    if (used == (int)(sizeof nodes / sizeof nodes[0])) exit(EXIT_FAILURE);
    Node *node = &nodes[used++];
    *node = (Node){.key = key, .left = left, .right = right};
    return node;
}

static Node *complete(const int keys[], int i) {
    if (i >= N) return NULL;
    Node *left = complete(keys, 2 * i + 1);
    Node *right = complete(keys, 2 * i + 2);
    return make(keys[i], left, right);
}

static Node *balanced(const int keys[], int n) {
    if (!n) return NULL;
    int m = n / 2;
    Node *left = balanced(keys, m);
    Node *right = balanced(keys + m + 1, n - m - 1);
    return make(keys[m], left, right);
}

static bool leaf(const Node *node) { return !node->left && !node->right; }

static void walk(const Node *node, int order, bool only_leaves) {
    if (!node) return;
    bool print = !only_leaves || leaf(node);
    if (order == 0 && print) printf(" %d", node->key);
    walk(node->left, order, only_leaves);
    if (order == 1 && print) printf(" %d", node->key);
    walk(node->right, order, only_leaves);
    if (order == 2 && print) printf(" %d", node->key);
}

static Measure measure(Node *node, int sizes[], int *ns, int heights[], int *nh) {
    if (!node) return (Measure){0, 0};
    Measure l = measure(node->left, sizes, ns, heights, nh);
    Measure r = measure(node->right, sizes, ns, heights, nh);
    if (l.size != r.size) sizes[(*ns)++] = node->key;
    if (l.height != r.height) heights[(*nh)++] = node->key;
    return (Measure){1 + l.size + r.size, 1 + (l.height > r.height ? l.height : r.height)};
}

static bool mirror(const Node *a, const Node *b) {
    if (!a || !b) return a == b;
    return a->key == b->key && mirror(a->left, b->right)
        && mirror(a->right, b->left);
}

static bool is_search(const Node *node, int low, int high) {
    if (!node) return true;
    return node->key >= low && node->key < high
        && is_search(node->left, low, node->key)
        && is_search(node->right, node->key, high);
}

static Node *search_insert(Node *node, int key) {
    if (!node) return make(key, NULL, NULL);
    if (key < node->key) node->left = search_insert(node->left, key);
    else node->right = search_insert(node->right, key);
    return node;
}

static Node *strict(const Node *node, int *removed) {
    if (!node) return NULL;
    Node *left = strict(node->left, removed);
    Node *right = strict(node->right, removed);
    if (!!left != !!right) {
        ++*removed;
        return left ? left : right;
    }
    return make(node->key, left, right);
}

static void routes(Node *node, Path *current, Path paths[], int *count) {
    if (!node) return;
    current->node[current->count++] = node;
    if (leaf(node)) paths[(*count)++] = *current;
    else {
        routes(node->left, current, paths, count);
        routes(node->right, current, paths, count);
    }
    --current->count;
}

static Path between(const Path *a, const Path *b) {
    int i = 0;
    while (a->node[i] == b->node[i]) ++i;
    Path result = {0};
    for (int j = a->count - 1; j >= i; --j)
        result.node[result.count++] = a->node[j];
    for (int j = i - 1; j < b->count; ++j)
        result.node[result.count++] = b->node[j];
    return result;
}

static int weight(const Path *path) {
    int sum = 0;
    for (int i = 0; i < path->count; ++i) sum += path->node[i]->key;
    return sum;
}

static void print_path(const Path *path) {
    for (int i = 0; i < path->count; ++i)
        printf("%s%d", i ? " → " : " ", path->node[i]->key);
    putchar('\n');
}

static void print_levels(Node *root);

static void print_paths(Node *root) {
    Path paths[N], current = {0}, extremes[4];
    int count = 0, best[4];
    routes(root, &current, paths, &count);
    int minimum = weight(&paths[0]);
    for (int i = 1; i < count; ++i)
        if (weight(&paths[i]) < minimum) minimum = weight(&paths[i]);
    for (int i = 0; i < count; ++i)
        if (weight(&paths[i]) == minimum) {
            printf("14. Путь веса %d:", minimum);
            print_path(&paths[i]);
        }

    print_levels(root);
    for (int i = 0; i < count; ++i)
        for (int j = i + 1; j < count; ++j) {
            Path path = between(&paths[i], &paths[j]);
            int length = path.count - 1, sum = weight(&path);
            int values[] = {length, sum, length, sum};
            for (int k = 0; k < 4; ++k)
                if ((i == 0 && j == 1)
                    || (k < 2 ? values[k] < best[k] : values[k] > best[k])) {
                    best[k] = values[k];
                    extremes[k] = path;
                }
        }
    if (count < 2) return;
    const char *label[] = {"мин. длина", "мин. вес", "макс. длина", "макс. вес"};
    for (int i = 0; i < 4; ++i) {
        printf("19. %s %d:", label[i], best[i]);
        print_path(&extremes[i]);
    }
}

static void print_levels(Node *root) {
    Node *queue[N] = {root};
    int total = 0, last = 0, tail = 1;
    puts("Уровень | 16. Максимум | 17. Внутр. | 17. Листья | 18. Сумма нечётного");
    for (int head = 0, level = 1; head < tail; ++level) {
        int end = tail, size = end - head, count = 0, sum = 0;
        int maximum = queue[head]->key;
        while (head < end) {
            Node *node = queue[head++];
            if (node->key > maximum) maximum = node->key;
            sum += node->key;
            if (leaf(node)) ++count;
            if (node->left) queue[tail++] = node->left;
            if (node->right) queue[tail++] = node->right;
        }
        if (maximum > 0) last = level;
        printf("%d | %d | %d | %d | ", level, maximum, size - count, count);
        if (level % 2) {
            total += sum;
            printf("%d\n", sum);
        } else puts("—");
    }
    printf("15. Последний уровень с положительными ключами: %d\n", last);
    printf("18. Общая сумма нечётных уровней: %d\n", total);
}

static void product(const int keys[]) {
    /* По одной десятичной цифре, начиная с младшей. */
    int digit[3 * N] = {1}, length = 1, sign = 1, count = 0;
    for (int i = 0; i < N; ++i) {
        int k = keys[i];
        if (k % 3) continue;
        ++count;
        if (k == 0) {
            puts("3. Произведение кратных 3: 0");
            return;
        }
        if (k < 0) sign = -sign;
        int carry = 0;
        for (int j = 0; j < length; ++j) {
            int value = digit[j] * abs(k) + carry;
            digit[j] = value % 10;
            carry = value / 10;
        }
        while (carry) {
            digit[length++] = carry % 10;
            carry /= 10;
        }
    }
    fputs("3. Произведение кратных 3: ", stdout);
    if (!count) puts("нет таких ключей");
    else {
        if (sign < 0) putchar('-');
        while (length) printf("%d", digit[--length]);
        putchar('\n');
    }
}

static BNode *new_bnode(void) {
    if (bused == LIMIT) exit(EXIT_FAILURE);
    BNode *node = &bnodes[bused++];
    *node = (BNode){0};
    return node;
}

static Split b_insert(BNode *node, int key) {
    int i = 0;
    while (i < node->count && key >= node->key[i]) ++i;
    bool is_leaf = !node->child[0];
    if (!is_leaf) {
        Split split = b_insert(node->child[i], key);
        if (!split.right) return split;
        key = split.key;
        for (int j = node->count; j > i; --j) node->child[j + 1] = node->child[j];
        node->child[i + 1] = split.right;
    }
    for (int j = node->count; j > i; --j) node->key[j] = node->key[j - 1];
    node->key[i] = key;
    if (++node->count < ORDER) return (Split){0};

    BNode *right = new_bnode();
    int middle = ORDER / 2;
    int first = middle + !is_leaf;
    right->count = ORDER - first;
    for (int j = 0; j < right->count; ++j) right->key[j] = node->key[first + j];
    if (is_leaf) {
        right->next = node->next;
        node->next = right;
    } else {
        for (int j = 0; j <= right->count; ++j)
            right->child[j] = node->child[first + j];
    }
    node->count = middle;
    return (Split){node->key[middle], right};
}

static BNode *b_add(BNode *root, int key) {
    Split split = b_insert(root, key);
    if (!split.right) return root;
    BNode *parent = new_bnode();
    parent->count = 1;
    parent->key[0] = split.key;
    parent->child[0] = root;
    parent->child[1] = split.right;
    return parent;
}

static bool red(const Node *node) { return node && node->red; }

static Node *rotate(Node *node, bool left) {
    Node *top;
    if (left) {
        top = node->right;
        node->right = top->left;
        top->left = node;
    } else {
        top = node->left;
        node->left = top->right;
        top->right = node;
    }
    top->red = node->red;
    node->red = true;
    return top;
}

static Node *rb_insert(Node *node, int key, int serial) {
    if (!node) {
        node = make(key, NULL, NULL);
        node->serial = serial;
        node->red = true;
        return node;
    }
    if (key < node->key || (key == node->key && serial < node->serial))
        node->left = rb_insert(node->left, key, serial);
    else node->right = rb_insert(node->right, key, serial);
    if (red(node->right) && !red(node->left)) node = rotate(node, true);
    if (red(node->left) && red(node->left->left)) node = rotate(node, false);
    if (red(node->left) && red(node->right)) {
        node->red = !node->red;
        node->left->red = node->right->red = false;
    }
    return node;
}

static Node *red_black(BNode *node) {
    while (node->child[0]) node = node->child[0];
    Node *root = NULL;
    int serial = 0;
    for (; node; node = node->next)
        for (int i = 0; i < node->count; ++i) {
            int key = node->key[i];
            printf(" %d", key);
            root = rb_insert(root, key, serial++);
            root->red = false;
        }
    putchar('\n');
    return root;
}

static void edge(int x, int y, int xx, int yy) {
    if (!svg) return;
    fprintf(svg, "<path d='M%d %d L%d %d' fill='none' stroke='#777'/>\n",
            x, y + 14, xx, yy - 14);
}

static void box(int x, int y, int width, const char *label, const char *color,
                const char *ink) {
    if (!svg) return;
    fprintf(svg, "<rect x='%d' y='%d' width='%d' height='28' rx='4' fill='%s' "
            "stroke='#555'/><text x='%d' y='%d' text-anchor='middle' "
            "fill='%s' font-size='14'>%s</text>\n",
            x - width / 2, y - 14, width, color, x, y + 5, ink, label);
}

static int paint(const Node *node, int y) {
    int l = node->left ? paint(node->left, y + 55) : -1;
    int r = node->right ? paint(node->right, y + 55) : -1;
    int x;
    if (l >= 0 && r >= 0) x = (l + r) / 2;
    else if (l >= 0) x = l + 12;
    else if (r >= 0) x = r - 12;
    else { x = cursor; cursor += 56; }
    if (l >= 0) edge(x, y, l, y + 55);
    if (r >= 0) edge(x, y, r, y + 55);
    char label[16];
    snprintf(label, sizeof label, "%d", node->key);
    box(x, y, 42, label, node->red ? "#aa2525" : "#303030", "white");
    return x;
}

static int paint_b(const BNode *node, int y) {
    int x, points[ORDER];
    char label[96] = "";
    for (int i = 0; i < node->count; ++i) {
        size_t length = strlen(label);
        snprintf(label + length, sizeof label - length, "%s%d",
                 i ? " | " : "", node->key[i]);
    }
    int width = 14 + 8 * (int)strlen(label);
    if (node->child[0]) {
        for (int i = 0; i <= node->count; ++i)
            points[i] = paint_b(node->child[i], y + 65);
        x = (points[0] + points[node->count]) / 2;
        for (int i = 0; i <= node->count; ++i) edge(x, y, points[i], y + 65);
    } else {
        x = cursor + width / 2;
        cursor += width + 12;
    }
    box(x, y, width, label, "#eee", "black");
    return x;
}

static int height(const Node *node) {
    if (!node) return 0;
    int l = height(node->left), r = height(node->right);
    return 1 + (l > r ? l : r);
}

static bool image(const char *name, const Node *node, const BNode *bnode) {
    /* Первый проход вычисляет ширину, второй записывает рисунок. */
    svg = NULL;
    cursor = bnode ? 20 : 40;
    if (bnode) paint_b(bnode, 30);
    else if (node) paint(node, 30);
    int width = cursor + 20, h = node ? height(node) * 55 + 5 : 100;
    if (bnode) {
        for (const BNode *p = bnode; p->child[0]; p = p->child[0]) h += 65;
    }
    svg = fopen(name, "w");
    if (!svg) return false;
    fprintf(svg, "<svg xmlns='http://www.w3.org/2000/svg' width='%d' height='%d'>\n",
            width, h);
    fprintf(svg, "<rect width='%d' height='%d' fill='white'/>\n", width, h);
    cursor = bnode ? 20 : 40;
    if (bnode) paint_b(bnode, 30);
    else if (node) paint(node, 30);
    else fputs("<text x='10' y='30'>∅</text>\n", svg);
    fputs("</svg>\n", svg);
    bool ok = !ferror(svg);
    return fclose(svg) == 0 && ok;
}

static bool show(Node *trees[], BNode *b, bool file_only) {
    const char *title[] = {"Исходное", "Дерево поиска", "Отрицательные",
        "Неотрицательные", "Строго бинарное", "B+", "Красно-чёрное"};
    FILE *html = fopen("trees.html", "w");
    if (!html) return false;
    fputs("<!doctype html><meta charset='utf-8'><title>Бинарные деревья</title>\n", html);
    for (int i = 0; i < 7; ++i) {
        char filename[20];
        snprintf(filename, sizeof filename, "tree%d.svg", i + 1);
        if (!image(filename, trees[i], i == 5 ? b : NULL)) {
            fclose(html);
            return false;
        }
        fprintf(html, "<h2>%s</h2><img src='%s' alt='%s'>\n",
                title[i], filename, title[i]);
    }
    bool ok = !ferror(html);
    if (fclose(html) || !ok) return false;
    if (!file_only && system("xdg-open ./trees.html") != 0)
        puts("Изображения деревьев сохранены в trees.html.");
    return true;
}

static void values(const char *label, const int keys[], int n) {
    fputs(label, stdout);
    for (int i = 0; i < n; ++i) printf(" %d", keys[i]);
    putchar('\n');
}

static int random_key(void) { return LOW + rand() % (HIGH - LOW + 1); }

int main(int argc, char **argv) {
    unsigned seed = (unsigned)time(NULL);
    bool file_only = false;
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--file-only") == 0) file_only = true;
        else if (strcmp(argv[i], "--seed") == 0 && i + 1 < argc) {
            char *end;
            const char *arg = argv[++i];
            unsigned long val = strtoul(arg, &end, 10);
            if (end == arg || *end || val != (unsigned)val) return 2;
            seed = (unsigned)val;
        } else return 2;
    }
    srand(seed);
    int keys[N], freq[HIGH - LOW + 1] = {0}, sum = 0, maximum = LOW, common = 0;
    for (int i = 0; i < N; ++i) {
        int key = keys[i] = random_key();
        int count = ++freq[key - LOW];
        if (count > common) common = count;
        if (key > maximum) maximum = key;
        sum += key;
    }
    Node *root = complete(keys, 0);
    int a[N], b[N], na = 0, nb = 0;
    measure(root, a, &na, b, &nb);
    values("1. Ключи по уровням:", keys, N);
    printf("2. Сумма: %d\n", sum);
    product(keys);
    values("4. Разное число потомков:", a, na);
    values("5. Разная высота поддеревьев:", b, nb);
    printf("6. Число вхождений %d: %d\n", X, freq[X - LOW]);
    printf("7. Максимум и число повторений: %d %d\n", maximum, freq[maximum - LOW]);
    printf("8. Повторы: %s\n", common > 1 ? "да" : "нет");
    printf("9. Наибольшая частота: %d\n", common);
    printf("10. Симметрия: %s\n", mirror(root->left, root->right) ? "да" : "нет");
    bool search_ok = is_search(root, LOW, HIGH + 1);
    printf("11. Дерево поиска: %s\n", search_ok ? "да" : "нет");
    Node *search = search_ok ? root : NULL;
    if (!search_ok)
        for (int i = 0; i < N; ++i) search = search_insert(search, keys[i]);
    fputs("12. Листья дерева поиска:", stdout);
    walk(search, 1, true);
    putchar('\n');

    int ordered[N], n = 0, negatives = 0;
    for (int k = LOW; k <= HIGH; ++k)
        for (int j = 0; j < freq[k - LOW]; ++j) {
            ordered[n++] = k;
            if (k < 0) ++negatives;
        }
    Node *negative = balanced(ordered, negatives);
    Node *other = balanced(ordered + negatives, n - negatives);
    printf("13. Размеры двух сбалансированных деревьев: %d %d\n",
           negatives, n - negatives);
    print_paths(root);

    int removed = 0;
    Node *full = strict(root, &removed);
    printf("20. Удалено вершин: %d\n", removed);
    const char *labels[] = {"префиксный", "инфиксный", "постфиксный"};
    const int orders[] = {1, 2, 0};
    for (int i = 0; i < 3; ++i) {
        int order = orders[i];
        printf("21. %s:", labels[order]);
        walk(root, order, false);
        putchar('\n');
    }
    BNode *plus = new_bnode();
    for (int i = 0; i < N; ++i) plus = b_add(plus, keys[i]);
    int added = random_key();
    plus = b_add(plus, added);
    printf("22. Добавленный ключ: %d\n", added);
    fputs("22. Ключи листьев B+:", stdout);
    Node *rb = red_black(plus);
    fputs("23. Ключи КЧ-дерева:", stdout);
    walk(rb, 1, false);
    putchar('\n');
    Node *trees[] = {root, search, negative, other, full, NULL, rb};
    if (!show(trees, plus, file_only)) {
        fputs("Не удалось сохранить изображения деревьев.\n", stderr);
        return 1;
    }
    return 0;
}
