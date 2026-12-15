// JAG 夏合宿 2026 Day1 G: Find Iotas
// 各テストケースで Yes / No（公式どおり大文字・小文字も区別）が想定解と一致するかと、Yes なら長さ 2N の数列が
// 1〜N をちょうど 2 個ずつ含み、(1, 2, ..., N) を部分列としてちょうど X 通り含むかを確かめる。
#include "testlib.h"
#include <string>
#include <vector>

// 数列を読んで確かめる（条件を満たさなければ stream に応じて不正解または想定解の誤り）
static void readSequence(InStream& stream, int tc, int n, long long x) {
    std::vector<int> count(n + 1, 0);
    std::vector<long long> dp(n + 1, 0);  // dp[k] = (1..k) を部分列として含む数（X を超えたら X + 1 で止める）
    dp[0] = 1;
    for (int i = 0; i < 2 * n; i++) {
        int a = stream.readInt();
        if (a < 1 || a > n) stream.quitf(_wa, "ケース %d: A_%d = %d が範囲 [1, %d] の外です", tc, i + 1, a, n);
        count[a]++;
        dp[a] = dp[a - 1] > x - dp[a] ? x + 1 : dp[a] + dp[a - 1];
    }
    for (int v = 1; v <= n; v++)
        if (count[v] != 2) stream.quitf(_wa, "ケース %d: %d が %d 個あります（2 個のはず）", tc, v, count[v]);
    if (dp[n] != x) stream.quitf(_wa, "ケース %d: (1, ..., N) を部分列として含む数が X ではありません", tc);
}

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    int t = inf.readInt();
    for (int tc = 1; tc <= t; tc++) {
        int n = inf.readInt();
        long long x = inf.readLong();

        std::string jury = ans.readToken();
        if (jury != "Yes" && jury != "No") quitf(_fail, "想定解の形式が不正（ケース %d）", tc);
        if (jury == "Yes") readSequence(ans, tc, n, x);

        std::string verdict = ouf.readToken();
        if (verdict != "Yes" && verdict != "No") quitf(_wa, "ケース %d: Yes か No を出力してください", tc);
        if (verdict == "Yes") {
            readSequence(ouf, tc, n, x);
            if (jury == "No") quitf(_fail, "ケース %d: 想定解は No なのに条件を満たす数列があります", tc);
        } else if (jury == "Yes") {
            quitf(_wa, "ケース %d: 条件を満たす数列があります", tc);
        }
    }
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "%d ケースすべて正解", t);
}
