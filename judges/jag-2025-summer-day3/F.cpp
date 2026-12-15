// JAG 夏合宿 2025 Day3 F: Ants Collision
// 各テストケースで No（公式どおり大文字・小文字も区別）か、長さ N の L / R の文字列を読む。
// 文字列なら、その向きで始めたときの各アリの衝突回数が A と一致するかを確かめる。No は想定解も No のときだけ正解。
// アリ i の衝突回数は、左にある右向きのアリの数 l と右にある左向きのアリの数 r から
// 2 min(l, r) + （右向きなら r > l、左向きなら l > r のとき 1）になる。
#include "testlib.h"
#include <algorithm>
#include <string>
#include <vector>

// 向きの文字列 s が衝突回数 a と合うか
static bool consistent(const std::string& s, const std::vector<long long>& a) {
    int n = a.size();
    if ((int)s.size() != n) return false;
    for (char c : s)
        if (c != 'L' && c != 'R') return false;
    std::vector<long long> leftR(n, 0), rightL(n, 0);
    for (int i = 1; i < n; i++) leftR[i] = leftR[i - 1] + (s[i - 1] == 'R');
    for (int i = n - 2; i >= 0; i--) rightL[i] = rightL[i + 1] + (s[i + 1] == 'L');
    for (int i = 0; i < n; i++) {
        long long l = leftR[i], r = rightL[i];
        long long count = 2 * std::min(l, r) + (s[i] == 'R' ? (r > l) : (l > r));
        if (count != a[i]) return false;
    }
    return true;
}

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    int t = inf.readInt();
    for (int tc = 1; tc <= t; tc++) {
        int n = inf.readInt();
        std::vector<long long> a(n);
        for (int i = 0; i < n; i++) a[i] = inf.readLong();

        std::string jury = ans.readToken();
        if (jury != "No" && !consistent(jury, a)) quitf(_fail, "想定解の向きが条件を満たしません（ケース %d）", tc);

        std::string out = ouf.readToken();
        if (out == "No") {
            if (jury != "No") quitf(_wa, "ケース %d: 条件を満たす向きがあります", tc);
        } else {
            if ((int)out.size() != n) quitf(_wa, "ケース %d: 長さ %d の文字列を出力してください", tc, n);
            if (!consistent(out, a)) quitf(_wa, "ケース %d: 衝突回数が一致しません", tc);
            if (jury == "No") quitf(_fail, "ケース %d: 想定解は No なのに条件を満たす向きがあります", tc);
        }
    }
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "%d ケースすべて正解", t);
}
