// JAG 夏合宿 2026 Day3 I: JAG City Marathon II
// 2N 個の曲がり角を読み、隣り合う曲がり角（最後と最初も）が同じ道路上の別の点で、横の道路・縦の道路をそれぞれ
// ちょうど 1 区間ずつ走り（したがって毎回曲がり、曲がる回数は 2N）、チェックポイント (i, P_i) がすべて曲がり角に含まれ、
// コースが自分自身と交わらないかを確かめる。各道路の区間が 1 つだけなので、交わりは横と縦の区間が互いの内部で交差するときに限られる。
#include "testlib.h"
#include <algorithm>
#include <vector>

static int n;
static std::vector<int> p;

struct Fenwick {
    std::vector<int> t;
    explicit Fenwick(int size) : t(size + 1, 0) {}
    void add(int i, int d) {
        for (; i < (int)t.size(); i += i & -i) t[i] += d;
    }
    int sum(int i) const {  // 1..i の和
        int s = 0;
        for (; i > 0; i -= i & -i) s += t[i];
        return s;
    }
};

static void readCourse(InStream& stream) {
    const int m = 2 * n;
    std::vector<int> x(m), y(m);
    for (int i = 0; i < m; i++) {
        x[i] = stream.readInt();
        y[i] = stream.readInt();
        if (x[i] < 1 || x[i] > n || y[i] < 1 || y[i] > n) stream.quitf(_wa, "%d 番目の曲がり角が範囲外です", i + 1);
    }
    // 横の道路 r の区間は列 [hl[r], hr[r]]、縦の道路 c の区間は行 [vl[c], vr[c]]
    std::vector<int> hl(n + 1, 0), hr(n + 1, 0), vl(n + 1, 0), vr(n + 1, 0);
    for (int i = 0; i < m; i++) {
        int j = (i + 1) % m;
        if (x[i] == x[j] && y[i] == y[j]) stream.quitf(_wa, "%d 番目の区間の長さが 0 です", i + 1);
        if (x[i] == x[j]) {
            if (hl[x[i]] != 0) stream.quitf(_wa, "横の道路 %d を 2 回以上走っています", x[i]);
            hl[x[i]] = std::min(y[i], y[j]);
            hr[x[i]] = std::max(y[i], y[j]);
        } else if (y[i] == y[j]) {
            if (vl[y[i]] != 0) stream.quitf(_wa, "縦の道路 %d を 2 回以上走っています", y[i]);
            vl[y[i]] = std::min(x[i], x[j]);
            vr[y[i]] = std::max(x[i], x[j]);
        } else {
            stream.quitf(_wa, "%d 番目の区間が道路に沿っていません", i + 1);
        }
    }
    for (int r = 1; r <= n; r++) {
        if (hl[r] == 0) stream.quitf(_wa, "横の道路 %d を走っていません", r);
        if (vl[r] == 0) stream.quitf(_wa, "縦の道路 %d を走っていません", r);
    }
    std::vector<char> seen(n + 1, 0);
    for (int i = 0; i < m; i++)
        if (y[i] == p[x[i]]) seen[x[i]] = 1;
    for (int r = 1; r <= n; r++)
        if (!seen[r]) stream.quitf(_wa, "チェックポイント (%d, %d) で曲がっていません", r, p[r]);
    // 交差の検出: 行の順に、内部にその行を含む縦の区間を列ごとに数え、横の区間の内部の列にあるかを調べる
    std::vector<std::vector<int> > startAt(n + 2), endAt(n + 2);
    for (int c = 1; c <= n; c++) {
        startAt[vl[c] + 1].push_back(c);  // 行 vl+1 〜 vr-1 で有効
        endAt[vr[c]].push_back(c);
    }
    Fenwick active(n);
    for (int r = 1; r <= n; r++) {
        for (int c : startAt[r]) active.add(c, 1);
        for (int c : endAt[r]) active.add(c, -1);
        if (hr[r] - hl[r] >= 2 && active.sum(hr[r] - 1) - active.sum(hl[r]) > 0)
            stream.quitf(_wa, "横の道路 %d の区間で、コースが自分自身と交わっています", r);
    }
}

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    n = inf.readInt();
    p.assign(n + 1, 0);
    for (int i = 1; i <= n; i++) p[i] = inf.readInt();
    readCourse(ans);
    readCourse(ouf);
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "正しいコース");
}
