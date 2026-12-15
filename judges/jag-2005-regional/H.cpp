// JAG 模擬地区予選 2005 H: Tiling Polygons
// 各ケースで、面積/3 個のタイル (x, y, z) が多角形の内側に重ならずに置けて、多角形全体を埋めるかを確かめる。
#include "testlib.h"
#include <string>
#include <vector>

struct Polygon {
    int width = 0, height = 0;
    std::vector<std::vector<int>> inside;  // inside[x][y]: マス (x, y)（右上の頂点が (x, y)）が多角形の内側か
    int area = 0;
};

static Polygon readPolygon(int n) {
    std::vector<int> xs(n), ys(n);
    Polygon p;
    for (int i = 0; i < n; i++) {
        xs[i] = inf.readInt();
        ys[i] = inf.readInt();
        p.width = std::max(p.width, xs[i]);
        p.height = std::max(p.height, ys[i]);
    }
    p.inside.assign(p.width + 2, std::vector<int>(p.height + 2, 0));
    for (int x = 1; x <= p.width; x++) {
        for (int y = 1; y <= p.height; y++) {
            // マスの中心 (x-0.5, y-0.5) から右へ伸ばした半直線が縦の辺と交わる回数（座標は2倍して整数で扱う）
            int cx = 2 * x - 1, cy = 2 * y - 1, crossings = 0;
            for (int i = 0; i < n; i++) {
                int j = (i + 1) % n;
                if (xs[i] != xs[j] || 2 * xs[i] < cx) continue;
                int lo = 2 * std::min(ys[i], ys[j]), hi = 2 * std::max(ys[i], ys[j]);
                if (lo < cy && cy < hi) crossings++;
            }
            if (crossings % 2 == 1) {
                p.inside[x][y] = 1;
                p.area++;
            }
        }
    }
    return p;
}

// stream から count 個のタイルを読み、多角形をちょうど埋めるか確かめる
static void checkTiling(InStream& stream, const Polygon& p, int count, int tc, TResult bad) {
    const char* who = (bad == _fail) ? "想定解" : "出力";
    std::vector<std::vector<int>> used(p.width + 2, std::vector<int>(p.height + 2, 0));
    for (int k = 1; k <= count; k++) {
        long long x = stream.readLong();
        long long y = stream.readLong();
        long long z = stream.readLong();
        if (z != 0 && z != 1) quitf(bad, "ケース %d: %s の %d 個目のタイルの向き %lld が不正です", tc, who, k, z);
        for (int d = -1; d <= 1; d++) {
            long long cx = x + (z == 0 ? d : 0), cy = y + (z == 1 ? d : 0);
            if (cx < 1 || cx > p.width || cy < 1 || cy > p.height || !p.inside[cx][cy])
                quitf(bad, "ケース %d: %s の %d 個目のタイル (%lld, %lld, %lld) が多角形からはみ出します", tc, who, k, x, y, z);
            if (used[cx][cy]) quitf(bad, "ケース %d: %s の %d 個目のタイル (%lld, %lld, %lld) がほかのタイルと重なります", tc, who, k, x, y, z);
            used[cx][cy] = 1;
        }
    }
}

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    int tc = 0;
    while (true) {
        int n = inf.readInt();
        if (n == 0) break;
        tc++;
        Polygon p = readPolygon(n);
        if (p.area % 3 != 0) quitf(_fail, "ケース %d: 面積 %d が3で割り切れません", tc, p.area);
        int count = p.area / 3;
        checkTiling(ans, p, count, tc, _fail);
        checkTiling(ouf, p, count, tc, _wa);
    }
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "%d ケースすべて正解", tc);
}
