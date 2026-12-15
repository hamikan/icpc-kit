// ICPC 2022 国内予選 E: 伝承の村
// 各データセットで Yes / No（大文字・小文字も区別）が想定解と一致するかと、Yes なら n 行 m 列の + と - の配置で、
// 各行・各列の調査員が帰還する（途中で負にならず最後が 0）ことと A・B の 1 / 0 が一致するかを確かめる。
#include "testlib.h"
#include <string>
#include <vector>

// 正気度が途中で負にならず、最後に 0 になるか
static bool returns(const std::string& s) {
    int sanity = 0;
    for (char c : s) {
        sanity += c == '+' ? 1 : -1;
        if (sanity < 0) return false;
    }
    return sanity == 0;
}

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    int dataset = 0;
    while (true) {
        int n = inf.readInt();
        int m = inf.readInt();
        if (n == 0 && m == 0) break;
        dataset++;
        std::string a = inf.readToken();
        std::string b = inf.readToken();

        // 配置を読んで条件を確かめる（ans から読むときの誤りは _fail になる）
        auto readGrid = [&](InStream& in, const char* who) {
            std::vector<std::string> grid(n);
            for (int i = 0; i < n; i++) {
                grid[i] = in.readToken();
                if ((int)grid[i].size() != m) in.quitf(_wa, "%s: データセット %d の %d 行目の長さが %d ではありません", who, dataset, i + 1, m);
                for (char c : grid[i])
                    if (c != '+' && c != '-') in.quitf(_wa, "%s: データセット %d に + と - 以外の文字があります", who, dataset);
            }
            for (int i = 0; i < n; i++)
                if (returns(grid[i]) != (a[i] == '1'))
                    in.quitf(_wa, "%s: データセット %d の東西方向 %d 人目の帰還が A と合いません", who, dataset, i + 1);
            for (int j = 0; j < m; j++) {
                std::string column;
                for (int i = 0; i < n; i++) column += grid[i][j];
                if (returns(column) != (b[j] == '1'))
                    in.quitf(_wa, "%s: データセット %d の南北方向 %d 人目の帰還が B と合いません", who, dataset, j + 1);
            }
        };

        std::string jury = ans.readToken();
        if (jury != "Yes" && jury != "No") quitf(_fail, "想定解の形式が不正です（データセット %d）", dataset);
        if (jury == "Yes") readGrid(ans, "想定解");

        std::string verdict = ouf.readToken();
        if (verdict != "Yes" && verdict != "No") quitf(_wa, "データセット %d: Yes か No を出力してください", dataset);
        if (verdict != jury) quitf(_wa, "データセット %d: %s ではなく %s が正しい答えです", dataset, verdict.c_str(), jury.c_str());
        if (verdict == "Yes") readGrid(ouf, "出力");
    }
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "%d データセットすべて正解", dataset);
}
