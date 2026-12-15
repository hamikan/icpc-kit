// JAG 夏合宿 2025 Day2 L: Arrange One More Office
// 各テストケースで Yes / No（公式どおり大文字・小文字も区別）が想定解と一致するかと、Yes なら配置後の盤面が
// 柱の位置を変えず、オフィスが正しく 2 マスずつで k+1 個あり、元のまま残るオフィスの数が想定解と同じ（最大）かを確かめる。
#include "testlib.h"
#include <string>
#include <vector>

static int h, w;
static std::vector<std::string> original;

// 盤面を読んで確かめ、元のまま残るオフィスの数を返す
static int readFloor(InStream& stream, int tc, int k) {
    std::vector<std::string> f(h);
    for (int i = 0; i < h; i++) {
        f[i] = stream.readToken();
        if ((int)f[i].size() != w) stream.quitf(_wa, "ケース %d: %d 行目の長さが %d ではありません", tc, i + 1, w);
        for (char c : f[i])
            if (std::string("#.^v<>").find(c) == std::string::npos)
                stream.quitf(_wa, "ケース %d: 使えない文字があります", tc);
    }
    int offices = 0, kept = 0;
    for (int i = 0; i < h; i++) {
        for (int j = 0; j < w; j++) {
            char c = f[i][j];
            if ((original[i][j] == '#') != (c == '#')) stream.quitf(_wa, "ケース %d: 柱の位置が変わっています (%d, %d)", tc, i + 1, j + 1);
            bool ok = true;
            if (c == '^') ok = i + 1 < h && f[i + 1][j] == 'v';
            if (c == 'v') ok = i >= 1 && f[i - 1][j] == '^';
            if (c == '<') ok = j + 1 < w && f[i][j + 1] == '>';
            if (c == '>') ok = j >= 1 && f[i][j - 1] == '<';
            if (!ok) stream.quitf(_wa, "ケース %d: オフィスの形が不正です (%d, %d)", tc, i + 1, j + 1);
            if (c == '^' || c == '<') {
                offices++;
                if (original[i][j] == c) kept++;  // 相方のマスも同じ向きなので、同じオフィスのまま
            }
        }
    }
    if (offices != k + 1) stream.quitf(_wa, "ケース %d: オフィスの数が %d です（%d 個のはず）", tc, offices, k + 1);
    return kept;
}

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    int t = inf.readInt();
    for (int tc = 1; tc <= t; tc++) {
        h = inf.readInt();
        w = inf.readInt();
        original.assign(h, "");
        int k = 0;
        for (int i = 0; i < h; i++) {
            original[i] = inf.readToken();
            for (char c : original[i]) k += c == '^' || c == '<';
        }

        std::string jury = ans.readToken();
        if (jury != "Yes" && jury != "No") quitf(_fail, "想定解の形式が不正（ケース %d）", tc);
        int juryKept = jury == "Yes" ? readFloor(ans, tc, k) : -1;

        std::string verdict = ouf.readToken();
        if (verdict != "Yes" && verdict != "No") quitf(_wa, "ケース %d: Yes か No を出力してください", tc);
        if (verdict == "Yes") {
            int kept = readFloor(ouf, tc, k);
            if (jury == "No") quitf(_fail, "ケース %d: 想定解は No なのに条件を満たす配置があります", tc);
            if (kept < juryKept) quitf(_wa, "ケース %d: 元のまま残るオフィスが %d 個で、最大（%d 個）ではありません", tc, kept, juryKept);
            if (kept > juryKept) quitf(_fail, "ケース %d: 元のまま残るオフィスが想定解より多い（%d > %d）", tc, kept, juryKept);
        } else if (jury == "Yes") {
            quitf(_wa, "ケース %d: 条件を満たす配置があります", tc);
        }
    }
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "%d ケースすべて正解", t);
}
