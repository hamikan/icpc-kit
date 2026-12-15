// JAG 模擬国内予選 2026 B: Rearrange
// 各テストケースで、S の文字を並べ替えた S と異なる文字列か、IMPOSSIBLE（公式どおり大文字・小文字も区別）を読む。
// IMPOSSIBLE は想定解も IMPOSSIBLE のときだけ正解。
#include "testlib.h"
#include <algorithm>
#include <string>

static bool valid(const std::string& s, const std::string& t) {
    if (t == s) return false;
    std::string a = s, b = t;
    std::sort(a.begin(), a.end());
    std::sort(b.begin(), b.end());
    return a == b;
}

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    int tc = 0;
    while (true) {
        int n = inf.readInt();
        if (n == 0) break;
        tc++;
        std::string s = inf.readToken();

        std::string jury = ans.readToken();
        bool juryPossible = jury != "IMPOSSIBLE";
        if (juryPossible && !valid(s, jury)) quitf(_fail, "想定解の文字列が不正（ケース %d）", tc);

        std::string out = ouf.readToken();
        if (out == "IMPOSSIBLE") {
            if (juryPossible) quitf(_wa, "ケース %d: 条件を満たす文字列があります", tc);
        } else {
            if (out == s) quitf(_wa, "ケース %d: 元の文字列と同じです", tc);
            if (!valid(s, out)) quitf(_wa, "ケース %d: S の文字の並べ替えではありません", tc);
            if (!juryPossible) quitf(_fail, "ケース %d: 想定解は IMPOSSIBLE なのに条件を満たす文字列があります", tc);
        }
    }
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "%d ケースすべて正解", tc);
}
