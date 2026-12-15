// JAG 冬合宿 2010 Day4 C: Fair Game
// 出力された x で、両者が最善を尽くしたときの点数の差（ハンデ込み）の絶対値が 10^-3 以下かを確かめる。
// 想定解が impossible のときだけ impossible を正解にする。
#include "testlib.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

static int n;
static double w;
static std::vector<int> c;
static std::vector<double> memo;
static std::vector<char> done;

// 取った品物の集合 mask から先の（先手の点 − 後手の点）。t は次の手番の番号（1 始まり）
static double play(int mask, int t, double x) {
    if (mask == (1 << n) - 1) return 0;
    if (done[mask]) return memo[mask];
    double best = (t % 2 == 1) ? -1e300 : 1e300;
    for (int i = 0; i < n; i++) {
        if (mask >> i & 1) continue;
        double gain = std::sin(x + t + c[i]);
        double rest = play(mask | 1 << i, t + 1, x);
        if (t % 2 == 1)
            best = std::max(best, rest + gain);
        else
            best = std::min(best, rest - gain);
    }
    done[mask] = 1;
    return memo[mask] = best;
}

// x のときの点数の差（ハンデ込み）
static double difference(double x) {
    memo.assign(1 << n, 0);
    done.assign(1 << n, 0);
    return play(0, 1, x) + (2 / (1 + std::exp(x / w)) - 1) * n;
}

static const double MAX_ERROR = 1e-3;

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    n = inf.readInt();
    w = inf.readInt();
    c.resize(n);
    for (int& v : c) v = inf.readInt();

    std::string jury = ans.readWord();
    bool jury_possible = jury != "impossible";
    if (jury_possible && !(std::fabs(difference(stringToDouble(ans, jury))) <= MAX_ERROR))
        quitf(_fail, "想定解の x では公平になりません");

    std::string token = ouf.readWord();
    if (token == "impossible") {
        if (jury_possible) quitf(_wa, "公平にする x があります");
    } else {
        double x = stringToDouble(ouf, token);
        if (!std::isfinite(x)) quitf(_wa, "x が有限の数ではありません");
        double d = difference(x);
        if (!(std::fabs(d) <= MAX_ERROR)) quitf(_wa, "点数の差が %.6g で、10^-3 を超えます", d);
        if (!jury_possible) quitf(_fail, "想定解は impossible なのに公平にする x があります");
    }
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "正解");
}
