// ICPC 2025 Asia Yokohama Regional J: ICPC Board
// 各テストケースで yes / no（小文字のみ）が想定解と一致するかと、yes なら n 行 m 列の I / C / P の盤が、
// 入力で読める文字と一致し、どの 2×2 の正方形も C が2つ・I が1つ・P が1つかを確かめる。
#include "testlib.h"
#include <string>
#include <vector>

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    int t = inf.readInt();
    for (int tc = 1; tc <= t; tc++) {
        int n = inf.readInt();
        int m = inf.readInt();
        std::vector<std::string> board(n);
        for (auto& row : board) row = inf.readToken();

        // 盤を読んで条件を確かめる（ans から読むときの誤りは _fail になる）
        auto readBoard = [&](InStream& in, const char* who) {
            std::vector<std::string> g(n);
            for (int i = 0; i < n; i++) {
                g[i] = in.readToken();
                if ((int)g[i].size() != m) in.quitf(_wa, "%s: ケース %d の %d 行目の長さが %d ではありません", who, tc, i + 1, m);
                for (int j = 0; j < m; j++) {
                    char c = g[i][j];
                    if (c != 'I' && c != 'C' && c != 'P') in.quitf(_wa, "%s: ケース %d に I, C, P 以外の文字があります", who, tc);
                    if (board[i][j] != '?' && board[i][j] != c)
                        in.quitf(_wa, "%s: ケース %d の (%d, %d) は %c のはずです", who, tc, i + 1, j + 1, board[i][j]);
                }
            }
            for (int i = 0; i + 1 < n; i++)
                for (int j = 0; j + 1 < m; j++) {
                    int ci = 0, cc = 0, cp = 0;
                    for (char c : {g[i][j], g[i][j + 1], g[i + 1][j], g[i + 1][j + 1]}) {
                        ci += c == 'I';
                        cc += c == 'C';
                        cp += c == 'P';
                    }
                    if (ci != 1 || cc != 2 || cp != 1)
                        in.quitf(_wa, "%s: ケース %d の (%d, %d) から始まる 2×2 の正方形が条件を満たしません", who, tc, i + 1, j + 1);
                }
        };

        std::string jury = ans.readToken();
        if (jury != "yes" && jury != "no") quitf(_fail, "想定解の形式が不正です（ケース %d）", tc);
        if (jury == "yes") readBoard(ans, "想定解");

        std::string verdict = ouf.readToken();
        if (verdict != "yes" && verdict != "no") quitf(_wa, "ケース %d: yes か no を出力してください", tc);
        if (verdict == "yes") {
            readBoard(ouf, "出力");
            if (jury == "no") quitf(_fail, "ケース %d: 想定解は no なのに条件を満たす盤があります", tc);
        } else if (jury == "yes") {
            quitf(_wa, "ケース %d: 条件を満たす盤があります", tc);
        }
    }
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "%d ケースすべて正解", t);
}
