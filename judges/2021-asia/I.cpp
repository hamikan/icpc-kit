// ICPC 2021 Asia Yokohama Regional I: “Even” Division
// 出力の分け方が、すべての頂点をちょうど1回ずつ含み、各部分が偶数個の頂点からなって連結で、
// それ以上分けられない（誘導部分グラフが木で、木の中の次数がすべて奇数）かを確かめる。
#include "testlib.h"
#include <numeric>
#include <utility>
#include <vector>

static int n, m;
static std::vector<std::pair<int, int>> edges;

static int findRoot(std::vector<int>& parent, int x) {
    while (parent[x] != x) x = parent[x] = parent[parent[x]];
    return x;
}

// 分け方を読んで条件を確かめる（ans から読むときの誤りは _fail になる）
static void readDivision(InStream& in, const char* who) {
    int k = in.readInt(1, n, "k");
    std::vector<int> group(n, -1);
    for (int i = 0; i < k; i++) {
        int size = in.readInt(1, n, "size");
        if (size % 2 != 0) in.quitf(_wa, "%s: %d 番目の部分の頂点数 %d が奇数です", who, i + 1, size);
        for (int j = 0; j < size; j++) {
            int v = in.readInt(0, n - 1, "node");
            if (group[v] != -1) in.quitf(_wa, "%s: 頂点 %d が2回以上現れます", who, v);
            group[v] = i;
        }
    }
    for (int v = 0; v < n; v++)
        if (group[v] == -1) in.quitf(_wa, "%s: 頂点 %d がどの部分にも含まれません", who, v);

    // 各部分の中の辺だけで、閉路がなく（木）、連結で、次数がすべて奇数か
    std::vector<int> parent(n), degree(n, 0);
    std::iota(parent.begin(), parent.end(), 0);
    int components = n;
    for (auto [a, b] : edges) {
        if (group[a] != group[b]) continue;
        int ra = findRoot(parent, a), rb = findRoot(parent, b);
        if (ra == rb) in.quitf(_wa, "%s: 頂点 %d を含む部分は閉路を含むので、さらに分けられます", who, a);
        parent[ra] = rb;
        components--;
        degree[a]++;
        degree[b]++;
    }
    if (components != k) in.quitf(_wa, "%s: 連結でない部分があります", who);
    for (int v = 0; v < n; v++)
        if (degree[v] % 2 == 0) in.quitf(_wa, "%s: 頂点 %d を含む部分はさらに分けられます", who, v);
}

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    n = inf.readInt();
    m = inf.readInt();
    for (int i = 0; i < m; i++) {
        int a = inf.readInt();
        int b = inf.readInt();
        edges.push_back({a, b});
    }
    readDivision(ans, "想定解");
    readDivision(ouf, "出力");
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "正解");
}
