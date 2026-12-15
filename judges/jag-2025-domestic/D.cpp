// JAG 模擬国内予選 2025 D: Guess the parentheses
// 最初に N を送る。「? L R」（1 ≤ L ≤ R ≤ N、N 回まで）に S の L〜R 文字目が正しい括弧列なら 1、そうでなければ 0 を返す。
// 不正な質問や回数オーバーには -1 を返して不正解。「! S」で隠された括弧列と一致すれば正解（回答は 1 回だけ）。
#include "testlib.h"
#include <algorithm>
#include <csignal>
#include <iostream>
#include <string>
#include <vector>

int main(int argc, char* argv[]) {
    registerInteraction(argc, argv);
    signal(SIGPIPE, SIG_IGN);  // 解答が先に終了していても、書き込みで落ちずに判定を続ける
    int n = inf.readInt();
    std::string secret = inf.readToken();
    if ((int)secret.size() != n) quitf(_fail, "入力の括弧列の長さが N と違います");

    // height[i] = 先頭 i 文字の ( の数 − ) の数。区間最小値を疎テーブルで求める
    std::vector<int> height(n + 1, 0);
    for (int i = 0; i < n; i++) height[i + 1] = height[i] + (secret[i] == '(' ? 1 : -1);
    std::vector<std::vector<int> > table(1, height);
    for (int k = 1; (1 << k) <= n + 1; k++) {
        std::vector<int> row(n + 2 - (1 << k));
        for (int i = 0; i < (int)row.size(); i++) row[i] = std::min(table[k - 1][i], table[k - 1][i + (1 << (k - 1))]);
        table.push_back(row);
    }
    auto rangeMin = [&](int l, int r) {  // height[l..r] の最小値
        int k = 31 - __builtin_clz(r - l + 1);
        return std::min(table[k][l], table[k][r - (1 << k) + 1]);
    };

    std::cout << n << std::endl;
    int queries = 0;
    while (true) {
        std::string command = ouf.readToken();
        if (command == "?") {
            if (++queries > n) {
                std::cout << -1 << std::endl;
                quitf(_wa, "質問が N = %d 回を超えました", n);
            }
            int l = ouf.readInt();
            int r = ouf.readInt();
            if (!(1 <= l && l <= r && r <= n)) {
                std::cout << -1 << std::endl;
                quitf(_wa, "質問 %d %d が範囲外です", l, r);
            }
            // S[l..r] が正しい括弧列 ⇔ 両端の高さが等しく、その間で高さがそれより下がらない
            bool balanced = height[l - 1] == height[r] && rangeMin(l - 1, r) >= height[l - 1];
            std::cout << (balanced ? 1 : 0) << std::endl;
        } else if (command == "!") {
            std::string guess = ouf.readToken();
            if (guess != secret) quitf(_wa, "答えが違います（質問 %d 回）", queries);
            if (!ouf.seekEof()) quitf(_wa, "答えの後に余分な出力があります");
            quitf(_ok, "正解（質問 %d 回）", queries);
        } else {
            std::cout << -1 << std::endl;
            quitf(_wa, "? か ! で始めてください");
        }
    }
}
