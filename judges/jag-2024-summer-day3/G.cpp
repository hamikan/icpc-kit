// JAG 夏合宿 2024 Day3 G: Interactive String Guessing
// 「? T」に T が秘密の文字列 S の部分文字列なら Yes、そうでなければ No を返す（質問は 1100 回まで）。
// T は a と b からなる長さ 1 以上 1000 以下。不正な質問や回数オーバーには Invalid を返して不正解。「! T」で T = S なら正解。
#include "testlib.h"
#include <csignal>
#include <iostream>
#include <string>
#include <vector>

static const int MAX_LEN = 1000;
static const int MAX_QUERIES = 1100;

static std::string secret;

// t が secret に含まれるか（KMP）
static bool contains(const std::string& t) {
    int n = t.size();
    std::vector<int> fail(n + 1, -1);
    for (int i = 0, k = -1; i < n; i++) {
        while (k >= 0 && t[k] != t[i]) k = fail[k];
        fail[i + 1] = ++k;
    }
    for (int i = 0, k = 0; i < (int)secret.size(); i++) {
        while (k >= 0 && t[k] != secret[i]) k = fail[k];
        if (++k == n) return true;
    }
    return false;
}

static bool wellFormed(const std::string& t) {
    if (t.empty() || (int)t.size() > MAX_LEN) return false;
    for (char c : t)
        if (c != 'a' && c != 'b') return false;
    return true;
}

static void invalid(const char* message) {
    std::cout << "Invalid" << std::endl;
    quitf(_wa, "%s", message);
}

int main(int argc, char* argv[]) {
    registerInteraction(argc, argv);
    signal(SIGPIPE, SIG_IGN);  // 解答が先に終了していても、書き込みで落ちずに判定を続ける
    secret = inf.readToken();
    int queries = 0;
    while (true) {
        std::string command = ouf.readToken();
        if (command == "?") {
            std::string t = ouf.readToken();
            if (!wellFormed(t)) invalid("質問の文字列が不正です");
            if (++queries > MAX_QUERIES) invalid("質問が 1100 回を超えました");
            std::cout << (contains(t) ? "Yes" : "No") << std::endl;
        } else if (command == "!") {
            std::string t = ouf.readToken();
            if (!wellFormed(t)) quitf(_wa, "答えの文字列が不正です");
            if (t != secret) quitf(_wa, "答えが違います（質問 %d 回）", queries);
            if (!ouf.seekEof()) quitf(_wa, "答えの後に余分な出力があります");
            quitf(_ok, "正解（質問 %d 回）", queries);
        } else {
            invalid("? か ! で始めてください");
        }
    }
}
