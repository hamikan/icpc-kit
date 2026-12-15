// ICPC 2025 Asia Yokohama Regional C: Seagull Population
// 最小の羽数 m が想定解と一致するかと、m が 2×10^5 以下なら m 羽の滞在期間 (s, t)（s > t なら年をまたぐ）で
// 毎日の羽数が入力どおりになるかを確かめる。
#include "testlib.h"
#include <vector>

static const long long EXAMPLE_LIMIT = 200000;

static int n;
static std::vector<long long> count;

// 羽数と滞在期間を読んで確かめる（ans から読むときの誤りは _fail になる）
static long long readAnswer(InStream& in, const char* who) {
    long long m = in.readLong(0, (long long)4e18, "m");
    if (m > EXAMPLE_LIMIT) return m;
    std::vector<long long> diff(n + 1, 0);
    for (long long k = 0; k < m; k++) {
        int s = in.readInt(1, n, "s") - 1;
        int t = in.readInt(1, n, "t") - 1;
        if (s <= t) {
            diff[s]++;
            diff[t + 1]--;
        } else {  // 年をまたぐ: [s, n-1] と [0, t]
            diff[s]++;
            diff[0]++;
            diff[t + 1]--;
        }
    }
    long long now = 0;
    for (int i = 0; i < n; i++) {
        now += diff[i];
        if (now != count[i]) in.quitf(_wa, "%s: %d 日目の羽数が %lld ではなく %lld になります", who, i + 1, count[i], now);
    }
    return m;
}

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    n = inf.readInt();
    count.resize(n);
    for (auto& b : count) b = inf.readInt();
    long long best = readAnswer(ans, "想定解");
    long long m = readAnswer(ouf, "出力");
    if (m > best) quitf(_wa, "%lld 羽は最小（%lld 羽）ではありません", m, best);
    if (m < best) {
        if (m <= EXAMPLE_LIMIT) quitf(_fail, "想定解（%lld 羽）より少ない %lld 羽で説明できます", best, m);
        quitf(_wa, "%lld 羽は最小（%lld 羽）ではありません", m, best);
    }
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "正解（%lld 羽）", m);
}
