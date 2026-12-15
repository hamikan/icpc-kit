// ICPC 2023 国内予選 C: 席替え
// 各データセットで、出力が 1〜n^2 を1回ずつ使った n 行 n 列の配置で、いま隣り合う2人の新しい席の
// マンハッタン距離がすべて ⌊n/2⌋ 以上かを確かめる。
#include "testlib.h"
#include <cstdlib>
#include <utility>
#include <vector>

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    int dataset = 0;
    while (true) {
        int n = inf.readInt();
        if (n == 0) break;
        dataset++;
        std::vector<std::vector<int>> now(n, std::vector<int>(n));
        for (auto& row : now)
            for (int& v : row) v = inf.readInt();

        // 配置を読んで条件を確かめる（ans から読むときの誤りは _fail になる）
        auto readSeats = [&](InStream& in, const char* who) {
            std::vector<std::pair<int, int>> seat(n * n + 1, {-1, -1});
            for (int i = 0; i < n; i++)
                for (int j = 0; j < n; j++) {
                    int v = in.readInt(1, n * n, "a");
                    if (seat[v].first != -1) in.quitf(_wa, "%s: データセット %d で生徒 %d が2回現れます", who, dataset, v);
                    seat[v] = {i, j};
                }
            for (int i = 0; i < n; i++)
                for (int j = 0; j < n; j++) {
                    int a = now[i][j];
                    // 右隣と下隣だけ見れば、隣り合う組をすべて調べられる
                    for (auto [di, dj] : {std::pair<int, int>{0, 1}, {1, 0}}) {
                        if (i + di >= n || j + dj >= n) continue;
                        int b = now[i + di][j + dj];
                        int d = std::abs(seat[a].first - seat[b].first) + std::abs(seat[a].second - seat[b].second);
                        if (d < n / 2)
                            in.quitf(_wa, "%s: データセット %d で生徒 %d と %d の距離が %d で、%d 未満です", who, dataset, a, b, d, n / 2);
                    }
                }
        };
        readSeats(ans, "想定解");
        readSeats(ouf, "出力");
    }
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "%d データセットすべて正解", dataset);
}
