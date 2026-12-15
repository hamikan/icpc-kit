// JAG 冬合宿 2007 Day3 E: Networking Company
// 各ケースで "Case k:" と possible / impossible を読み、possible なら N-1 本の辺の番号が全域木になり、会社 X（c=0）の辺がちょうど K 本かを確かめる。
#include "testlib.h"
#include <numeric>
#include <string>
#include <vector>

struct Edge {
    int x, y, c;
};

// stream から N-1 本の辺の番号を読み、条件を満たすか確かめる
static bool validTree(InStream& stream, int n, int k, const std::vector<Edge>& edges, std::string& why) {
    std::vector<int> parent(n);
    std::iota(parent.begin(), parent.end(), 0);
    auto find = [&](int v) {
        while (parent[v] != v) v = parent[v] = parent[parent[v]];
        return v;
    };
    int fromX = 0;
    for (int i = 0; i < n - 1; i++) {
        long long id = stream.readLong();
        if (id < 1 || id > (long long)edges.size()) { why = format("辺の番号 %lld が範囲外です", id); return false; }
        const Edge& e = edges[id - 1];
        int a = find(e.x), b = find(e.y);
        if (a == b) { why = format("辺 %lld で閉路ができます", id); return false; }
        parent[a] = b;
        if (e.c == 0) fromX++;
    }
    if (fromX != k) { why = format("会社 X の辺が %d 本です（%d 本必要）", fromX, k); return false; }
    return true;
}

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    int tc = 0;
    while (true) {
        int n = inf.readInt();
        int m = inf.readInt();
        int k = inf.readInt();
        if (n == 0 && m == 0 && k == 0) break;
        tc++;
        std::vector<Edge> edges(m);
        for (Edge& e : edges) {
            e.x = inf.readInt(1, n) - 1;
            e.y = inf.readInt(1, n) - 1;
            e.c = inf.readInt(0, 1);
        }
        std::string header = format("%d:", tc);
        if (ans.readToken() != "Case" || ans.readToken() != header) quitf(_fail, "想定解の \"Case %d:\" が不正です", tc);
        if (ouf.readToken() != "Case" || ouf.readToken() != header) quitf(_wa, "ケース %d: \"Case %d:\" がありません", tc, tc);

        std::string why;
        std::string jury = ans.readToken();
        if (jury != "possible" && jury != "impossible") quitf(_fail, "想定解が不正（ケース %d）", tc);
        if (jury == "possible" && !validTree(ans, n, k, edges, why)) quitf(_fail, "想定解が不正（ケース %d）: %s", tc, why.c_str());

        std::string got = ouf.readToken();
        if (got != "possible" && got != "impossible") quitf(_wa, "ケース %d: possible か impossible を出力してください", tc);
        if (got == "impossible") {
            if (jury == "possible") quitf(_wa, "ケース %d: 条件を満たす全域木があります", tc);
            continue;
        }
        if (!validTree(ouf, n, k, edges, why)) quitf(_wa, "ケース %d: %s", tc, why.c_str());
        if (jury == "impossible") quitf(_fail, "ケース %d: 想定解は impossible なのに条件を満たす全域木があります", tc);
    }
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "%d ケースすべて正解", tc);
}
