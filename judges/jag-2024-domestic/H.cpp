// JAG 模擬国内予選 2024 H: 物理実験
// 各データセットで x0（0 以上 m-1 以下）と v（1 以上 2m 以下）を読み、時刻 1〜t の波の位置と向きが記録と（順不同で）一致するか確かめる。
#include "testlib.h"
#include <algorithm>
#include <string>
#include <utility>
#include <vector>

typedef std::vector<std::pair<long long, char> > Records;

// 時刻 0 に座標 x0 で右向き、速さ v のとき、時刻 1〜t の (座標, 向き) を並べ替えたものが records と一致するか
static bool consistent(long long m, const Records& records, long long x0, long long v) {
    const long long period = 2 * m;  // 往復を長さ 2m の円周上の移動とみなす
    Records got;
    got.reserve(records.size());
    long long p = x0;
    for (size_t i = 0; i < records.size(); i++) {
        p = (p + v) % period;
        if (p < m) got.push_back(std::make_pair(p, 'R'));
        else got.push_back(std::make_pair(period - p, 'L'));  // p = m のときは座標 m で左向き
    }
    std::sort(got.begin(), got.end());
    return got == records;
}

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    int ds = 0;
    while (true) {
        long long m = inf.readLong();
        int t = inf.readInt();
        if (m == 0 && t == 0) break;
        ds++;
        Records records(t);
        for (int i = 0; i < t; i++) {
            records[i].first = inf.readLong();
            std::string d = inf.readToken();
            if (d != "L" && d != "R") quitf(_fail, "入力の向きが不正（データセット %d）", ds);
            records[i].second = d[0];
        }
        std::sort(records.begin(), records.end());

        long long jx = ans.readLong();
        long long jv = ans.readLong();
        if (jx < 0 || jx > m - 1 || jv < 1 || jv > 2 * m || !consistent(m, records, jx, jv))
            quitf(_fail, "想定解が条件を満たしません（データセット %d）", ds);

        long long x0 = ouf.readLong();
        long long v = ouf.readLong();
        if (x0 < 0 || x0 > m - 1) quitf(_wa, "データセット %d: x0 = %lld が範囲 [0, %lld] の外です", ds, x0, m - 1);
        if (v < 1 || v > 2 * m) quitf(_wa, "データセット %d: v = %lld が範囲 [1, %lld] の外です", ds, v, 2 * m);
        if (!consistent(m, records, x0, v)) quitf(_wa, "データセット %d: 記録と矛盾します", ds);
    }
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "%d データセットすべて正解", ds);
}
