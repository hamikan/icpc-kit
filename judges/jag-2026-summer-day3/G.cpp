// JAG 夏合宿 2026 Day3 G: Guess Palindrome
// 最初に N を送る。「? T」（T は a と b からなる長さ 1 以上 N 以下、⌊N/2⌋ 回まで）に、T が S に（重なりも含めて）
// 現れる回数を返す。不正な質問や回数オーバーは不正解。「! S」で隠された回文と一致すれば正解（回答は 1 回だけ）。
#include "testlib.h"
#include <csignal>
#include <iostream>
#include <string>

static bool wellFormed(const std::string& t, int n) {
    if (t.empty() || (int)t.size() > n) return false;
    for (char c : t)
        if (c != 'a' && c != 'b') return false;
    return true;
}

int main(int argc, char* argv[]) {
    registerInteraction(argc, argv);
    signal(SIGPIPE, SIG_IGN);  // 解答が先に終了していても、書き込みで落ちずに判定を続ける
    std::string secret = inf.readToken();
    const int n = secret.size();
    const int maxQueries = n / 2;
    std::cout << n << std::endl;
    int queries = 0;
    while (true) {
        std::string command = ouf.readToken();
        if (command == "?") {
            if (++queries > maxQueries) quitf(_wa, "質問が ⌊N/2⌋ = %d 回を超えました", maxQueries);
            std::string t = ouf.readToken();
            if (!wellFormed(t, n)) quitf(_wa, "質問の文字列が不正です");
            int count = 0;
            for (int i = 0; i + (int)t.size() <= n; i++)
                if (secret.compare(i, t.size(), t) == 0) count++;
            std::cout << count << std::endl;
        } else if (command == "!") {
            std::string t = ouf.readToken();
            if (!wellFormed(t, n)) quitf(_wa, "答えの文字列が不正です");
            if (t != secret) quitf(_wa, "答えが違います（質問 %d 回）", queries);
            if (!ouf.seekEof()) quitf(_wa, "答えの後に余分な出力があります");
            quitf(_ok, "正解（質問 %d 回）", queries);
        } else {
            quitf(_wa, "? か ! で始めてください");
        }
    }
}
