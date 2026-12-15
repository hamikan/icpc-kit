// ICPC 2023 Asia Yokohama Regional K: Probing the Disk
// 「query x1 y1 x2 y2」（0〜10^5 の整数、異なる2点、1024 回まで）に、線分のうち円板に重なる部分の長さを
// 小数点以下7桁で返し、「answer x y r」が中心と半径に一致するかを確かめる。答えたあとに余分な出力があれば不正解。
#include "testlib.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <string>

static const int SIDE = 100000;
static const int QUERY_LIMIT = 1024;

static long long cx, cy, cr;

// 線分 (x1, y1)-(x2, y2) と円板（中心 (cx, cy)、半径 cr）の共通部分の長さ
static double overlap(long long x1, long long y1, long long x2, long long y2) {
    long long vx = x2 - x1, vy = y2 - y1;
    long long px = x1 - cx, py = y1 - cy;
    long long a = vx * vx + vy * vy;           // |v|^2
    long long b = px * vx + py * vy;           // (P1 - C)·v
    long long c = px * px + py * py - cr * cr; // |P1 - C|^2 - r^2
    long long qx = x2 - cx, qy = y2 - cy;
    double length = std::sqrt((double)a);
    if (c <= 0 && qx * qx + qy * qy <= cr * cr) return length;  // 線分がすべて円板の中
    __int128 disc = (__int128)b * b - (__int128)a * c;            // 判別式（整数で正確に）
    if (disc <= 0) return 0.0;                                     // 交わらないか接するだけ
    // 線分の始点からの距離で、直線と円の交わる区間は [mid - half, mid + half]
    double mid = -(double)b / length;
    double half = std::sqrt((double)disc / (double)a);
    double lo = std::max(0.0, mid - half), hi = std::min(length, mid + half);
    return hi > lo ? hi - lo : 0.0;
}

int main(int argc, char* argv[]) {
    registerInteraction(argc, argv);
    cx = inf.readInt();
    cy = inf.readInt();
    cr = inf.readInt();
    int queries = 0;
    while (true) {
        std::string type = ouf.readToken();
        if (type == "query") {
            if (++queries > QUERY_LIMIT) quitf(_wa, "質問が %d 回を超えました", QUERY_LIMIT);
            int x1 = ouf.readInt(0, SIDE, "x1");
            int y1 = ouf.readInt(0, SIDE, "y1");
            int x2 = ouf.readInt(0, SIDE, "x2");
            int y2 = ouf.readInt(0, SIDE, "y2");
            if (x1 == x2 && y1 == y2) quitf(_wa, "線分の両端が同じ点です");
            std::cout << std::fixed << std::setprecision(7) << overlap(x1, y1, x2, y2) << std::endl;
        } else if (type == "answer") {
            int x = ouf.readInt(), y = ouf.readInt(), r = ouf.readInt();
            if (x != cx || y != cy || r != cr)
                quitf(_wa, "答え (%d, %d, %d) は誤り（正しくは (%lld, %lld, %lld)）", x, y, r, cx, cy, cr);
            if (!ouf.seekEof()) quitf(_wa, "答えのあとに余分な出力があります");
            tout << queries << std::endl;
            quitf(_ok, "正解（質問 %d 回）", queries);
        } else {
            quitf(_wa, "query か answer を出力してください（%s が出力されました）", type.c_str());
        }
    }
}
