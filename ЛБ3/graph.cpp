#include <iostream>
#include <numeric>
#include <string>
#include <utility>
#include <vector>
using namespace std;
using Graph = vector<vector<int>>;
using Edge = pair<int, int>;

Graph makeGraph(int n, const vector<Edge> &edges) {
  Graph g(n, vector<int>(n));
  for (int i = 0; i < int(edges.size()); i++) {
    int u = edges[i].first - 1;
    int v = edges[i].second - 1;
    g[u][v] = 1;
    g[v][u] = 1;
  }
  return g;
}
vector<int> degrees(const Graph &g) {
  int n = int(g.size());
  vector<int> d(n, 0);
  for (int i = 0; i < n; i++) {
    for (int j = 0; j < n; j++) {
      d[i] += g[i][j];
    }
  }
  return d;
}
int reachable(const Graph &g, int start) {
  vector<int> seen(g.size()), stack{start};
  seen[start] = 1;
  while (!stack.empty()) {
    int u = stack.back();
    stack.pop_back();
    for (int v = 0; v < int(g.size()); ++v)
      if (g[u][v] && !seen[v]) {
        seen[v] = 1;
        stack.push_back(v);
      }
  }
  return accumulate(seen.begin(), seen.end(), 0);
}
bool connected(const Graph &g) {
  return !g.empty() && reachable(g, 0) == int(g.size());
}
int eulerType(const Graph &g) {
  if (!connected(g))
    return 0;
  vector<int> d = degrees(g);
  int odd = 0;
  for (int i = 0; i < int(d.size()); i++) {
    if (d[i] % 2 != 0)
      odd++;
  }
  if (odd == 0)
    return 2;
  if (odd == 2)
    return 1;
  return 0;
}
vector<int> euler(Graph g) {
  if (!eulerType(g))
    return {};
  vector<int> d = degrees(g);
  int u = 0;
  for (int v = 0; v < int(g.size()); ++v)
    if (d[v] % 2) {
      u = v;
      break;
    }
  vector<int> path{u};
  while (true) {
    int chosen = -1;
    int degree = accumulate(g[u].begin(), g[u].end(), 0);
    for (int v = 0; v < int(g.size()); ++v)
      if (g[u][v]) {
        int before = reachable(g, u);
        g[u][v] = g[v][u] = 0;
        bool bridge = reachable(g, u) < before;
        g[u][v] = g[v][u] = 1;
        if (degree == 1 || !bridge) {
          chosen = v;
          break;
        }
      }
    if (chosen < 0)
      break;
    g[u][chosen] = g[chosen][u] = 0;
    u = chosen;
    path.push_back(u);
  }
  return path;
}
bool findHamilton(const Graph &g, bool cycle, vector<int> &path,
                  vector<int> &used) {
  int n = int(g.size());
  if (int(path.size()) == n) {
    if (!cycle)
      return true;
    return g[path.back()][path[0]] != 0;
  }
  int u = path.back();
  for (int v = 0; v < n; v++) {
    if (used[v] == 0 && g[u][v] == 1) {
      used[v] = 1;
      path.push_back(v);
      if (findHamilton(g, cycle, path, used))
        return true;
      path.pop_back();
      used[v] = 0;
    }
  }
  return false;
}

vector<int> hamilton(const Graph &g, bool cycle) {
  int n = int(g.size());
  if (n == 0 || (cycle && n < 3))
    return {};
  int starts = n;
  if (cycle)
    starts = 1;
  for (int start = 0; start < starts; start++) {
    vector<int> path;
    vector<int> used(n, 0);
    path.push_back(start);
    used[start] = 1;
    if (findHamilton(g, cycle, path, used)) {
      if (cycle)
        path.push_back(start);
      return path;
    }
  }
  return {};
}

void printPath(const string &label, const vector<int> &path) {
  cout << label << ": ";
  if (path.empty())
    cout << "нет";
  for (size_t i = 0; i < path.size(); ++i)
    cout << (i ? " -> " : "") << path[i] + 1;
  cout << '\n';
}
void show(const Graph &g) {
  cout << "Степени: ";
  for (int d : degrees(g))
    cout << d << ' ';
  cout << "\nЭйлеров граф: " << (eulerType(g) == 2 ? "да" : "нет") << '\n';
  printPath("Эйлерова цепь", euler(g));
  vector<int> hc = hamilton(g, true);
  cout << "Гамильтонов граф: " << (!hc.empty() ? "да" : "нет") << '\n';
  printPath("Гамильтонов цикл", hc);
  printPath("Гамильтонов путь", hamilton(g, false));
}
int main() {
  Graph g = makeGraph(8, {{1, 2},
                          {1, 6},
                          {2, 3},
                          {2, 5},
                          {2, 8},
                          {3, 4},
                          {3, 6},
                          {4, 5},
                          {5, 6},
                          {5, 8},
                          {6, 7},
                          {7, 8}});
  cout << "Вариант 12. Исходный граф\n";
  show(g);
  g[2][7] = 1;
  g[7][2] = 1;
  cout << "\nДобавлено ребро (3,8). Итоговый граф\n";
  show(g);
  cout << "Матрица смежности итогового графа\n";
  for (const auto &row : g) {
    for (int x : row)
      cout << x << ' ';
    cout << '\n';
  }
  return 0;
}
