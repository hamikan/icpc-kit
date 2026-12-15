// ICPC 2024 国内予選 E: カラフルな住宅街
// 各データセットで Yes / No（大文字・小文字も区別）が想定解と一致するかと、Yes なら 0〜n の n 行 n 列の配置を
// 東西南北のどこから見ても、手前の家の色が左から c_1, ..., c_n の順に見える（家のない行・列があれば見え方が合わない）かを確かめる。
#include "testlib.h"
#include <string>
#include <vector>

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    int dataset = 0;
    while (true) {
        int n = inf.readInt();
        if (n == 0) break;
        dataset++;
        std::vector<int> color(n);
        for (int& x : color) x = inf.readInt();

        // 配置を読んで、4 方向からの見え方を確かめる（ans から読むときの誤りは _fail になる）
        auto readTown = [&](InStream& in, const char* who) {
            std::vector<std::vector<int>> a(n, std::vector<int>(n));
            for (auto& row : a)
                for (int& x : row) x = in.readInt(0, n, "a");
            // 西から見る（左が北）、東から見る（左が南）、北から見る（左が東）、南から見る（左が西）
            const char* names[4] = {"西", "東", "北", "南"};
            for (int dir = 0; dir < 4; dir++) {
                for (int p = 0; p < n; p++) {
                    int seen = 0;
                    for (int q = 0; q < n && seen == 0; q++) {
                        int i, j;
                        if (dir == 0) i = p, j = q;
                        else if (dir == 1) i = n - 1 - p, j = n - 1 - q;
                        else if (dir == 2) i = q, j = n - 1 - p;
                        else i = n - 1 - q, j = p;
                        seen = a[i][j];
                    }
                    if (seen != color[p])
                        in.quitf(_wa, "%s: データセット %d で%sから見た左から %d 番目が %d ではありません", who, dataset, names[dir], p + 1, color[p]);
                }
            }
        };

        std::string jury = ans.readToken();
        if (jury != "Yes" && jury != "No") quitf(_fail, "想定解の形式が不正です（データセット %d）", dataset);
        if (jury == "Yes") readTown(ans, "想定解");

        std::string verdict = ouf.readToken();
        if (verdict != "Yes" && verdict != "No") quitf(_wa, "データセット %d: Yes か No を出力してください", dataset);
        if (verdict != jury) quitf(_wa, "データセット %d: %s ではなく %s が正しい答えです", dataset, verdict.c_str(), jury.c_str());
        if (verdict == "Yes") readTown(ouf, "出力");
    }
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "%d データセットすべて正解", dataset);
}
