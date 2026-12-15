// JAG 模擬国内予選 2024 I: 橋の建造計画 2
// 各データセットで -1 か、会社の数 K と各橋の担当会社を読む。どの会社の橋を除いても連結であること、
// 会社 1〜K がそれぞれ 1 本以上担当すること、K が想定解（最小）と等しいことを確かめる。
#include "testlib.h"
#include <numeric>
#include <utility>
#include <vector>

struct UnionFind {
    std::vector<int> parent;
    explicit UnionFind(int n) : parent(n) { std::iota(parent.begin(), parent.end(), 0); }
    int find(int x) {
        while (parent[x] != x) x = parent[x] = parent[parent[x]];
        return x;
    }
    void unite(int a, int b) { parent[find(a)] = find(b); }
};

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    int ds = 0;
    while (true) {
        int n = inf.readInt();
        int m = inf.readInt();
        if (n == 0 && m == 0) break;
        ds++;
        std::vector<std::pair<int, int> > edges(m);
        for (int i = 0; i < m; i++) {
            edges[i].first = inf.readInt() - 1;
            edges[i].second = inf.readInt() - 1;
        }

        int jury = ans.readInt();
        if (jury != -1) {
            if (jury < 1) quitf(_fail, "想定解の K が不正（データセット %d）", ds);
            for (int i = 0; i < m; i++) ans.readInt();
        }

        int k = ouf.readInt();
        if (k == -1) {
            if (jury != -1) quitf(_wa, "データセット %d: 条件を満たす割り当てがあります", ds);
            continue;
        }
        if (k < 1 || k > m) quitf(_wa, "データセット %d: K = %d が不正です", ds, k);
        std::vector<int> company(m);
        std::vector<int> count(k + 1, 0);
        for (int i = 0; i < m; i++) {
            company[i] = ouf.readInt();
            if (company[i] < 1 || company[i] > k)
                quitf(_wa, "データセット %d: %d 番目の橋の会社番号 %d が範囲 [1, %d] の外です", ds, i + 1, company[i], k);
            count[company[i]]++;
        }
        for (int c = 1; c <= k; c++)
            if (count[c] == 0) quitf(_wa, "データセット %d: 会社 %d が担当する橋がありません", ds, c);
        for (int c = 1; c <= k; c++) {
            UnionFind uf(n);
            int components = n;
            for (int i = 0; i < m; i++) {
                if (company[i] == c) continue;
                int a = uf.find(edges[i].first), b = uf.find(edges[i].second);
                if (a != b) {
                    uf.unite(a, b);
                    components--;
                }
            }
            if (components != 1)
                quitf(_wa, "データセット %d: 会社 %d の橋が通れないと島が行き来できなくなります", ds, c);
        }
        if (jury == -1) quitf(_fail, "データセット %d: 想定解は -1 なのに条件を満たす割り当てがあります", ds);
        if (k > jury) quitf(_wa, "データセット %d: 会社の数 %d が最小（%d）ではありません", ds, k, jury);
        if (k < jury) quitf(_fail, "データセット %d: 会社の数 %d が想定解 %d より少ない", ds, k, jury);
    }
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "%d データセットすべて正解", ds);
}
