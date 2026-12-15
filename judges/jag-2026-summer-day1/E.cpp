// JAG 夏合宿 2026 Day1 E: JAG City Marathon I
// L と 2N 個の曲がり角を読み、隣り合う曲がり角（最後と最初も）が同じ道路上の別の点で、毎回向きが変わり、
// 横の道路・縦の道路をそれぞれちょうど 1 区間ずつ走り、チェックポイント (i, P_i) がすべて曲がり角に含まれ、
// コースの長さが L と一致して、その L が想定解（最大）と等しいかを確かめる。
#include "testlib.h"
#include <cstdlib>
#include <vector>

static int n;
static std::vector<int> p;

// コースを読んで確かめ、長さを返す
static long long readCourse(InStream& stream) {
    const long long maxLength = 2LL * n * (n - 1);
    long long claimed = stream.readLong();
    if (claimed < 0 || claimed > maxLength) stream.quitf(_wa, "L = %lld が範囲 [0, %lld] の外です", claimed, maxLength);
    const int m = 2 * n;
    std::vector<int> x(m), y(m);
    for (int i = 0; i < m; i++) {
        x[i] = stream.readInt();
        y[i] = stream.readInt();
        if (x[i] < 1 || x[i] > n || y[i] < 1 || y[i] > n) stream.quitf(_wa, "%d 番目の曲がり角が範囲外です", i + 1);
    }
    std::vector<int> direction(m);  // 0: 横の道路（x が同じ）、1: 縦の道路（y が同じ）
    std::vector<int> horizontal(n + 1, 0), vertical(n + 1, 0);
    long long length = 0;
    for (int i = 0; i < m; i++) {
        int j = (i + 1) % m;
        if (x[i] == x[j] && y[i] == y[j]) stream.quitf(_wa, "%d 番目の区間の長さが 0 です", i + 1);
        if (x[i] == x[j]) {
            direction[i] = 0;
            horizontal[x[i]]++;
            length += std::abs(y[i] - y[j]);
        } else if (y[i] == y[j]) {
            direction[i] = 1;
            vertical[y[i]]++;
            length += std::abs(x[i] - x[j]);
        } else {
            stream.quitf(_wa, "%d 番目の区間が道路に沿っていません", i + 1);
        }
    }
    for (int i = 0; i < m; i++)
        if (direction[(i + m - 1) % m] == direction[i]) stream.quitf(_wa, "%d 番目の曲がり角で曲がっていません", i + 1);
    for (int r = 1; r <= n; r++) {
        if (horizontal[r] != 1) stream.quitf(_wa, "横の道路 %d を走る区間が %d 個です", r, horizontal[r]);
        if (vertical[r] != 1) stream.quitf(_wa, "縦の道路 %d を走る区間が %d 個です", r, vertical[r]);
    }
    std::vector<char> seen(n + 1, 0);
    for (int i = 0; i < m; i++)
        if (y[i] == p[x[i]]) seen[x[i]] = 1;
    for (int r = 1; r <= n; r++)
        if (!seen[r]) stream.quitf(_wa, "チェックポイント (%d, %d) で曲がっていません", r, p[r]);
    if (claimed != length) stream.quitf(_wa, "L = %lld ですが、コースの長さは %lld です", claimed, length);
    return length;
}

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    n = inf.readInt();
    p.assign(n + 1, 0);
    for (int i = 1; i <= n; i++) p[i] = inf.readInt();

    long long best = readCourse(ans);
    long long length = readCourse(ouf);
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    if (length < best) quitf(_wa, "コースの長さ %lld が最大（%lld）ではありません", length, best);
    if (length > best) quitf(_fail, "コースの長さ %lld が想定解 %lld より長い", length, best);
    quitf(_ok, "長さ %lld の最長のコース", length);
}
