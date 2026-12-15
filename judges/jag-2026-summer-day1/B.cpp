// JAG 夏合宿 2026 Day1 B: XOR Cycle
// 各テストケースで Yes と X_1..X_N（0 以上 2^30 未満）か、No（公式どおり大文字・小文字も区別）を読む。
// Yes なら X_i ≡ (A_i xor X_{i-1}) + (B_i xor X_{i-1}) (mod 2^30)（X_0 = X_N）をすべて満たすかを確かめる。
// No は想定解も No のときだけ正解。
#include "testlib.h"
#include <string>
#include <vector>

static const long long MOD = 1LL << 30;

static int n;
static std::vector<long long> a, b;

// Yes の後の X を読んで確かめる
static void readSequence(InStream& stream, int tc) {
    std::vector<long long> x(n);
    for (int i = 0; i < n; i++) {
        x[i] = stream.readLong();
        if (x[i] < 0 || x[i] >= MOD) stream.quitf(_wa, "ケース %d: X_%d = %lld が範囲 [0, 2^30) の外です", tc, i + 1, x[i]);
    }
    for (int i = 0; i < n; i++) {
        long long prev = x[(i + n - 1) % n];
        if (((a[i] ^ prev) + (b[i] ^ prev)) % MOD != x[i]) stream.quitf(_wa, "ケース %d: i = %d で式が成り立ちません", tc, i + 1);
    }
}

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    int t = inf.readInt();
    for (int tc = 1; tc <= t; tc++) {
        n = inf.readInt();
        a.assign(n, 0);
        b.assign(n, 0);
        for (int i = 0; i < n; i++) {
            a[i] = inf.readLong();
            b[i] = inf.readLong();
        }

        std::string jury = ans.readToken();
        if (jury != "Yes" && jury != "No") quitf(_fail, "想定解の形式が不正（ケース %d）", tc);
        if (jury == "Yes") readSequence(ans, tc);

        std::string verdict = ouf.readToken();
        if (verdict != "Yes" && verdict != "No") quitf(_wa, "ケース %d: Yes か No を出力してください", tc);
        if (verdict == "Yes") {
            readSequence(ouf, tc);
            if (jury == "No") quitf(_fail, "ケース %d: 想定解は No なのに条件を満たす X があります", tc);
        } else if (jury == "Yes") {
            quitf(_wa, "ケース %d: 条件を満たす X があります", tc);
        }
    }
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "%d ケースすべて正解", t);
}
