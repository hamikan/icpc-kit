// JAG 夏合宿 2026 Day1 J: Sliding Puzzle on Tree
// 各テストケースで Yes / No（公式どおり大文字・小文字も区別）が想定解と一致するかと、Yes なら N-1 個の辺番号の列が、
// 毎回まだ選んでいない辺で、ちょうど片方の端点に石がある辺を選び、石をもう片方へ動かせているかを確かめる。
#include "testlib.h"
#include <string>
#include <vector>

static int n;
static std::vector<int> eu, ev, stone;

// 操作列を読んで確かめる
static void readOperations(InStream& stream, int tc) {
    std::vector<int> a = stone;
    std::vector<char> used(n, 0);
    for (int step = 1; step <= n - 1; step++) {
        int e = stream.readInt();
        if (e < 1 || e > n - 1) stream.quitf(_wa, "ケース %d: %d 回目の辺番号 %d が範囲 [1, %d] の外です", tc, step, e, n - 1);
        if (used[e]) stream.quitf(_wa, "ケース %d: 辺 %d を 2 回選んでいます（%d 回目）", tc, e, step);
        int u = eu[e], v = ev[e];
        if (a[u] == a[v]) stream.quitf(_wa, "ケース %d: %d 回目の辺 %d は、石がちょうど片方の端点にある辺ではありません", tc, step, e);
        used[e] = 1;
        a[u] ^= 1;
        a[v] ^= 1;
    }
}

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    int t = inf.readInt();
    for (int tc = 1; tc <= t; tc++) {
        n = inf.readInt();
        eu.assign(n, 0);
        ev.assign(n, 0);
        for (int i = 1; i <= n - 1; i++) {
            eu[i] = inf.readInt();
            ev[i] = inf.readInt();
        }
        stone.assign(n + 1, 0);
        for (int i = 1; i <= n; i++) stone[i] = inf.readInt();

        std::string jury = ans.readToken();
        if (jury != "Yes" && jury != "No") quitf(_fail, "想定解の形式が不正（ケース %d）", tc);
        if (jury == "Yes") readOperations(ans, tc);

        std::string verdict = ouf.readToken();
        if (verdict != "Yes" && verdict != "No") quitf(_wa, "ケース %d: Yes か No を出力してください", tc);
        if (verdict == "Yes") {
            readOperations(ouf, tc);
            if (jury == "No") quitf(_fail, "ケース %d: 想定解は No なのに条件を満たす操作列があります", tc);
        } else if (jury == "Yes") {
            quitf(_wa, "ケース %d: 条件を満たす操作列があります", tc);
        }
    }
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "%d ケースすべて正解", t);
}
