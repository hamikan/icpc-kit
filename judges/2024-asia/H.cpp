// ICPC 2024 Asia Yokohama Regional H: Remodeling the Dungeon 2
// Yes / No（大文字・小文字も区別）が想定解と一致するかと、Yes なら出力の配置が、入力の扉をいくつかふさいだだけで、
// 部屋どうしが扉でつながる木になっていて、扉が1つだけの部屋どうしの道のりがすべて偶数（そうした部屋のマス目の
// 市松模様の色がすべて同じ）かを確かめる。
#include "testlib.h"
#include <string>
#include <utility>
#include <vector>

static int h, w;
static std::vector<std::string> original;

// 配置を読んで条件を確かめる（ans から読むときの誤りは _fail になる）
static void readDungeon(InStream& in, const char* who) {
    std::vector<std::string> g(2 * h + 1);
    for (int i = 0; i < 2 * h + 1; i++) {
        g[i] = in.readToken();
        if ((int)g[i].size() != 2 * w + 1) in.quitf(_wa, "%s: %d 行目の長さが %d ではありません", who, i + 1, 2 * w + 1);
        for (int j = 0; j < 2 * w + 1; j++) {
            char c = g[i][j];
            if (c != '#' && c != '.') in.quitf(_wa, "%s: # と . 以外の文字があります", who);
            if (original[i][j] == '#' && c != '#') in.quitf(_wa, "%s: %d 行 %d 文字目は # のままでなければなりません", who, i + 1, j + 1);
            if (i % 2 == 1 && j % 2 == 1 && original[i][j] == '.' && c != '.')
                in.quitf(_wa, "%s: 部屋 (%d, %d) が部屋でなくなっています", who, (i + 1) / 2, (j + 1) / 2);
        }
    }
    auto room = [&](int r, int c) { return g[2 * r + 1][2 * c + 1] == '.'; };
    const int dr[] = {-1, 1, 0, 0}, dc[] = {0, 0, -1, 1};
    // 部屋 (r, c) の扉の数
    auto degree = [&](int r, int c) {
        int d = 0;
        for (int k = 0; k < 4; k++) {
            int nr = r + dr[k], nc = c + dc[k];
            if (nr < 0 || nr >= h || nc < 0 || nc >= w) continue;
            if (g[2 * r + 1 + dr[k]][2 * c + 1 + dc[k]] == '.') d++;
        }
        return d;
    };
    long long rooms = 0, degreeSum = 0;
    int startR = -1, startC = -1;
    bool evenLeaf = false, oddLeaf = false;
    for (int r = 0; r < h; r++)
        for (int c = 0; c < w; c++) {
            if (!room(r, c)) continue;
            rooms++;
            int d = degree(r, c);
            degreeSum += d;
            if (d == 1) ((r + c) % 2 == 0 ? evenLeaf : oddLeaf) = true;
            if (startR < 0) startR = r, startC = c;
        }
    if (degreeSum != 2 * (rooms - 1)) in.quitf(_wa, "%s: 扉の数が（部屋の数 - 1）ではないので木になっていません", who);
    // 扉をたどって全部屋に行けるか
    std::vector<std::vector<char>> seen(h, std::vector<char>(w, 0));
    std::vector<std::pair<int, int>> stack{{startR, startC}};
    seen[startR][startC] = 1;
    long long reached = 1;
    while (!stack.empty()) {
        auto [r, c] = stack.back();
        stack.pop_back();
        for (int k = 0; k < 4; k++) {
            int nr = r + dr[k], nc = c + dc[k];
            if (nr < 0 || nr >= h || nc < 0 || nc >= w || seen[nr][nc] || !room(nr, nc)) continue;
            if (g[2 * r + 1 + dr[k]][2 * c + 1 + dc[k]] != '.') continue;
            seen[nr][nc] = 1;
            reached++;
            stack.push_back({nr, nc});
        }
    }
    if (reached != rooms) in.quitf(_wa, "%s: 部屋どうしがつながっていません", who);
    if (evenLeaf && oddLeaf) in.quitf(_wa, "%s: 扉が1つの部屋どうしで、奇数個の扉を通る道があります", who);
}

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    h = inf.readInt();
    w = inf.readInt();
    original.resize(2 * h + 1);
    for (auto& row : original) row = inf.readToken();

    std::string jury = ans.readToken();
    if (jury != "Yes" && jury != "No") quitf(_fail, "想定解の形式が不正です");
    if (jury == "Yes") readDungeon(ans, "想定解");

    std::string verdict = ouf.readToken();
    if (verdict != "Yes" && verdict != "No") quitf(_wa, "Yes か No を出力してください");
    if (verdict == "Yes") {
        readDungeon(ouf, "出力");
        if (jury == "No") quitf(_fail, "想定解は No なのに条件を満たす配置があります");
    } else if (jury == "Yes") {
        quitf(_wa, "条件を満たす配置があります");
    }
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "正解（%s）", verdict.c_str());
}
