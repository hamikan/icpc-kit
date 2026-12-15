// ICPC 2021 国内予選 F: 完璧主義な王女様
// 各データセットで、訓練する組の数 k が最小値（想定解と同じ）か、訓練後にどの「スパイと遂行可能な任務の組」も
// ある完全マッチング（全員に任務を1つずつ割り当てる方法）に含まれるかを確かめる。
// 完全マッチング M を1つ固定すると、組 (s, t) が使えるのは、スパイ s から t を担当するスパイへの辺を張った
// 有向グラフで両者が同じ強連結成分にあるときに限る。最小値は、縮約グラフの（孤立していない）始点と終点の数の大きい方。
#include "testlib.h"
#include <algorithm>
#include <queue>
#include <utility>
#include <vector>

// Hopcroft–Karp で完全マッチングを求める。spyOf[t]: 任務 t を担当するスパイ（1 始まり）
static std::vector<int> perfectMatching(int n, const std::vector<std::vector<int>>& adj) {
    std::vector<int> taskOf(n + 1, 0), spyOf(n + 1, 0), dist(n + 1);
    while (true) {
        std::queue<int> q;
        bool found = false;
        for (int s = 1; s <= n; s++) {
            if (taskOf[s] == 0) {
                dist[s] = 0;
                q.push(s);
            } else {
                dist[s] = -1;
            }
        }
        while (!q.empty()) {
            int s = q.front();
            q.pop();
            for (int t : adj[s]) {
                int u = spyOf[t];
                if (u == 0) found = true;
                else if (dist[u] == -1) {
                    dist[u] = dist[s] + 1;
                    q.push(u);
                }
            }
        }
        if (!found) break;
        std::vector<size_t> it(n + 1, 0);
        // 反復版の DFS で、層を1つずつ進む増加路を探す
        for (int root = 1; root <= n; root++) {
            if (taskOf[root] != 0) continue;
            std::vector<int> path{root};
            while (!path.empty()) {
                int s = path.back();
                if (it[s] == adj[s].size()) {
                    dist[s] = -1;
                    path.pop_back();
                    continue;
                }
                int t = adj[s][it[s]++];
                int u = spyOf[t];
                if (u == 0) {
                    // 増加路を反転する
                    for (int i = (int)path.size() - 1; i >= 0; i--) {
                        int v = path[i];
                        int prev = taskOf[v];
                        taskOf[v] = t;
                        spyOf[t] = v;
                        t = prev;
                    }
                    break;
                }
                if (dist[u] == dist[s] + 1) path.push_back(u);
            }
        }
    }
    for (int s = 1; s <= n; s++)
        if (taskOf[s] == 0) quitf(_fail, "入力に完全マッチングがありません");
    return spyOf;
}

// 強連結成分分解（反復版の Tarjan）。comp[v] は 0 始まりの成分番号
static int stronglyConnected(int n, const std::vector<std::vector<int>>& graph, std::vector<int>& comp) {
    std::vector<int> order(n + 1, -1), low(n + 1, 0), stack;
    std::vector<size_t> iter(n + 1, 0);
    std::vector<char> onStack(n + 1, 0);
    comp.assign(n + 1, -1);
    int visited = 0, comps = 0;
    for (int s = 1; s <= n; s++) {
        if (order[s] != -1) continue;
        std::vector<int> call{s};
        order[s] = low[s] = visited++;
        stack.push_back(s);
        onStack[s] = 1;
        while (!call.empty()) {
            int v = call.back();
            if (iter[v] < graph[v].size()) {
                int w = graph[v][iter[v]++];
                if (order[w] == -1) {
                    order[w] = low[w] = visited++;
                    stack.push_back(w);
                    onStack[w] = 1;
                    call.push_back(w);
                } else if (onStack[w]) {
                    low[v] = std::min(low[v], order[w]);
                }
                continue;
            }
            call.pop_back();
            if (!call.empty()) low[call.back()] = std::min(low[call.back()], low[v]);
            if (low[v] == order[v]) {
                while (true) {
                    int w = stack.back();
                    stack.pop_back();
                    onStack[w] = 0;
                    comp[w] = comps;
                    if (w == v) break;
                }
                comps++;
            }
        }
    }
    return comps;
}

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    int dataset = 0;
    while (true) {
        int n = inf.readInt();
        int m = inf.readInt();
        if (n == 0 && m == 0) break;
        dataset++;
        std::vector<std::vector<int>> adj(n + 1);
        for (int i = 0; i < m; i++) {
            int s = inf.readInt();
            int t = inf.readInt();
            adj[s].push_back(t);
        }
        std::vector<int> spyOf = perfectMatching(n, adj);

        // スパイ s → 任務 t の担当スパイ、の有向グラフと、その縮約での最小の訓練回数
        std::vector<std::vector<int>> graph(n + 1);
        for (int s = 1; s <= n; s++)
            for (int t : adj[s])
                if (spyOf[t] != s) graph[s].push_back(spyOf[t]);
        std::vector<int> comp;
        int comps = stronglyConnected(n, graph, comp);
        std::vector<char> hasIn(comps, 0), hasOut(comps, 0);
        for (int s = 1; s <= n; s++)
            for (int u : graph[s])
                if (comp[s] != comp[u]) {
                    hasOut[comp[s]] = 1;
                    hasIn[comp[u]] = 1;
                }
        int sources = 0, sinks = 0;
        for (int c = 0; c < comps; c++) {
            if (hasOut[c] && !hasIn[c]) sources++;
            if (hasIn[c] && !hasOut[c]) sinks++;
        }
        int minimum = std::max(sources, sinks);

        // 訓練計画を読み、訓練後のすべての組がどれかの完全マッチングに含まれるかを確かめる
        auto readPlan = [&](InStream& in, const char* who) {
            int k = in.readInt(0, n, "k");
            std::vector<std::vector<int>> extended = graph;
            for (int i = 0; i < k; i++) {
                int x = in.readInt(1, n, "x");
                int y = in.readInt(1, n, "y");
                if (spyOf[y] != x) extended[x].push_back(spyOf[y]);
            }
            std::vector<int> after;
            stronglyConnected(n, extended, after);
            for (int s = 1; s <= n; s++)
                for (int u : extended[s])
                    if (after[s] != after[u])
                        in.quitf(_wa, "%s: データセット %d で、どの割り当てにも使えない組があります", who, dataset);
            return k;
        };
        int juryK = readPlan(ans, "想定解");
        if (juryK != minimum) quitf(_fail, "データセット %d: 想定解の k=%d が最小値 %d と違います", dataset, juryK, minimum);
        int k = readPlan(ouf, "出力");
        if (k != minimum) quitf(_wa, "データセット %d: 訓練回数 %d は最小 (%d) ではありません", dataset, k, minimum);
    }
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "%d データセットすべて正解", dataset);
}
