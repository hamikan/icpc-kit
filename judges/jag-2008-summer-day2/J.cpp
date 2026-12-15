// JAG 夏合宿 2008 Day2 J: Tile Puzzle
// 各データセットで、出力された押す回数（0〜6）で目標の色になるかを確かめる。-1（不可能）は想定解も -1 のときだけ正解。
#include "testlib.h"
#include <vector>

using Grid = std::vector<std::vector<int>>;

// 押す回数 touch で盤面の色が goal になるか（押したマスと周りの 8 マスが 1 色進む。端は反対側の端とつながる）
static bool reaches(const Grid& goal, const Grid& touch, int n) {
    Grid color(n, std::vector<int>(n, 0));
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++)
            for (int di = -1; di <= 1; di++)
                for (int dj = -1; dj <= 1; dj++) {
                    int& c = color[(i + di + n) % n][(j + dj + n) % n];
                    c = (c + touch[i][j]) % 7;
                }
    return color == goal;
}

// 1つのデータセットの答えを読む。-1 なら false、そうでなければ touch に読み込んで true
static bool readAnswer(InStream& in, int n, Grid& touch, int tc) {
    int first = in.readInt();
    if (first == -1) return false;
    touch.assign(n, std::vector<int>(n, 0));
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++) {
            int t = (i == 0 && j == 0) ? first : in.readInt();
            if (t < 0 || t > 6) in.quitf(_wa, "データセット %d: 押す回数 %d は 0〜6 の範囲外です", tc, t);
            touch[i][j] = t;
        }
    return true;
}

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    int tc = 0;
    while (true) {
        int n = inf.readInt();
        if (n == 0) break;
        tc++;
        Grid goal(n, std::vector<int>(n));
        for (auto& row : goal)
            for (auto& c : row) c = inf.readInt();

        Grid jury, touch;
        bool jury_possible = readAnswer(ans, n, jury, tc);
        if (jury_possible && !reaches(goal, jury, n)) quitf(_fail, "データセット %d: 想定解の押し方では目標になりません", tc);

        bool possible = readAnswer(ouf, n, touch, tc);
        if (possible) {
            if (!reaches(goal, touch, n)) quitf(_wa, "データセット %d: 目標の色になりません", tc);
            if (!jury_possible) quitf(_fail, "データセット %d: 想定解は -1 なのに目標にできる押し方があります", tc);
        } else if (jury_possible) {
            quitf(_wa, "データセット %d: 目標にできる押し方があります", tc);
        }
    }
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "%d データセットすべて正解", tc);
}
