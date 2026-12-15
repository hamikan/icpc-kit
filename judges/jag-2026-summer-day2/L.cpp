// JAG 夏合宿 2026 Day2 L: Edge Exchanges
// i = 1..N-1 について j（1 ≤ j ≤ N-1）を読み、A から辺 i を除いて B の辺 j を加えたものと、
// B から辺 j を除いて A の辺 i を加えたものが、どちらも木になるか（辺 j の両端が A の辺 i で分かれる側の別々にあり、
// 辺 i の両端が B の辺 j で分かれる側の別々にある）を確かめる。
#include "testlib.h"
#include <utility>
#include <vector>

struct RootedTree {
    int n;
    std::vector<std::vector<int> > adj;
    std::vector<int> parent, tin, tout;
    explicit RootedTree(int n_) : n(n_), adj(n_ + 1), parent(n_ + 1, 0), tin(n_ + 1, 0), tout(n_ + 1, 0) {}
    void build() {  // 頂点 1 を根にした DFS（再帰を使わない）
        int timer = 0;
        std::vector<std::pair<int, int> > stack;
        stack.push_back(std::make_pair(1, 0));
        parent[1] = 0;
        tin[1] = timer++;
        while (!stack.empty()) {
            int v = stack.back().first;
            int& k = stack.back().second;
            if (k < (int)adj[v].size()) {
                int w = adj[v][k++];
                if (w == parent[v]) continue;
                parent[w] = v;
                tin[w] = timer++;
                stack.push_back(std::make_pair(w, 0));
            } else {
                tout[v] = timer;
                stack.pop_back();
            }
        }
    }
    bool inSubtree(int root, int v) const { return tin[root] <= tin[v] && tin[v] < tout[root]; }
    int child(int a, int b) const { return parent[b] == a ? b : a; }  // 辺 (a, b) の子の側の端点
};

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    int n = inf.readInt();
    std::vector<int> u(n), v(n), x(n), y(n);
    RootedTree a(n), b(n);
    for (int i = 1; i <= n - 1; i++) {
        u[i] = inf.readInt();
        v[i] = inf.readInt();
        a.adj[u[i]].push_back(v[i]);
        a.adj[v[i]].push_back(u[i]);
    }
    for (int j = 1; j <= n - 1; j++) {
        x[j] = inf.readInt();
        y[j] = inf.readInt();
        b.adj[x[j]].push_back(y[j]);
        b.adj[y[j]].push_back(x[j]);
    }
    a.build();
    b.build();

    auto valid = [&](int i, int j) {
        int ca = a.child(u[i], v[i]);
        int cb = b.child(x[j], y[j]);
        return a.inSubtree(ca, x[j]) != a.inSubtree(ca, y[j]) && b.inSubtree(cb, u[i]) != b.inSubtree(cb, v[i]);
    };
    for (int i = 1; i <= n - 1; i++) {
        int jj = ans.readInt();
        if (jj < 1 || jj > n - 1 || !valid(i, jj)) quitf(_fail, "想定解の %d 行目が条件を満たしません", i);
        int j = ouf.readInt();
        if (j < 1 || j > n - 1) quitf(_wa, "%d 行目: j = %d が範囲 [1, %d] の外です", i, j, n - 1);
        if (!valid(i, j)) quitf(_wa, "%d 行目: 辺 %d と辺 %d を交換すると木になりません", i, i, j);
    }
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "%d 行すべて正解", n - 1);
}
