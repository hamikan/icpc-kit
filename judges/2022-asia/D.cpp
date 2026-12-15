// ICPC 2022 Asia Yokohama Regional D: Move One Coin
// 出力の移動（(x0, y0) の硬貨を空いている (x1, y1) へ）のあと、元の模様が 90 度回転と平行移動で目標の模様に一致するかを確かめる。
#include "testlib.h"
#include <algorithm>
#include <set>
#include <string>
#include <utility>
#include <vector>

using Coins = std::vector<std::pair<long long, long long>>;  // (x, y)

static Coins readPattern(int& h, int& w) {
    h = inf.readInt();
    w = inf.readInt();
    Coins coins;
    for (int y = 0; y < h; y++) {
        std::string row = inf.readToken();
        for (int x = 0; x < (int)row.size(); x++)
            if (row[x] == 'o') coins.push_back({x, y});
    }
    return coins;
}

// 左上が原点になるように平行移動して並べる
static Coins normalize(Coins c) {
    long long mx = c[0].first, my = c[0].second;
    for (auto [x, y] : c) {
        mx = std::min(mx, x);
        my = std::min(my, y);
    }
    for (auto& [x, y] : c) {
        x -= mx;
        y -= my;
    }
    std::sort(c.begin(), c.end());
    return c;
}

static int h, w;
static Coins source, target;
static std::set<std::pair<long long, long long>> occupied;

// 移動を読んで確かめる（ans から読むときの誤りは _fail になる）
static void readMove(InStream& in, const char* who) {
    long long x0 = in.readInt(), y0 = in.readInt();
    long long x1 = in.readInt(), y1 = in.readInt();
    if (x0 < 0 || x0 >= w || y0 < 0 || y0 >= h) in.quitf(_wa, "%s: (%lld, %lld) は範囲外です", who, x0, y0);
    if (!occupied.count({x0, y0})) in.quitf(_wa, "%s: (%lld, %lld) に硬貨がありません", who, x0, y0);
    if (occupied.count({x1, y1})) in.quitf(_wa, "%s: 移動先 (%lld, %lld) は空いていません", who, x1, y1);
    Coins moved;
    for (auto c : source)
        if (c != std::make_pair(x0, y0)) moved.push_back(c);
    moved.push_back({x1, y1});
    for (int r = 0; r < 4; r++) {
        if (normalize(moved) == target) return;
        for (auto& [x, y] : moved) {  // 90 度回転
            long long nx = -y, ny = x;
            x = nx;
            y = ny;
        }
    }
    in.quitf(_wa, "%s: 移動後の模様が目標の模様に一致しません", who);
}

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    source = readPattern(h, w);
    int H, W;
    target = normalize(readPattern(H, W));
    if (source.size() != target.size()) quitf(_fail, "硬貨の数が違います");
    occupied.insert(source.begin(), source.end());
    readMove(ans, "想定解");
    readMove(ouf, "出力");
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "正解");
}
