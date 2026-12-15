// JAG 模擬国内予選 2026 E: 秘密の数と最大公約数
// 「? x y」（0 ≤ x, y ≤ 10^18、100 回まで）に gcd(a + x, b + y) を返す。不正な質問や回数オーバーには -1 を返して不正解。
// 「! a b」で秘密の数と一致すれば正解（回答は 1 回だけ）。
#include "testlib.h"
#include <csignal>
#include <iostream>
#include <numeric>
#include <string>

static const long long MAX_XY = 1000000000000000000LL;
static const int MAX_QUERIES = 100;

int main(int argc, char* argv[]) {
    registerInteraction(argc, argv);
    signal(SIGPIPE, SIG_IGN);  // 解答が先に終了していても、書き込みで落ちずに判定を続ける
    long long a = inf.readLong();
    long long b = inf.readLong();
    int queries = 0;
    while (true) {
        std::string command = ouf.readToken();
        if (command == "?") {
            if (++queries > MAX_QUERIES) {
                std::cout << -1 << std::endl;
                quitf(_wa, "質問が %d 回を超えました", MAX_QUERIES);
            }
            long long x = ouf.readLong();
            long long y = ouf.readLong();
            if (x < 0 || x > MAX_XY || y < 0 || y > MAX_XY) {
                std::cout << -1 << std::endl;
                quitf(_wa, "質問 %lld %lld が範囲 [0, 10^18] の外です", x, y);
            }
            std::cout << std::gcd(a + x, b + y) << std::endl;
        } else if (command == "!") {
            long long ga = ouf.readLong();
            long long gb = ouf.readLong();
            if (ga != a || gb != b) quitf(_wa, "答えが違います（質問 %d 回）", queries);
            if (!ouf.seekEof()) quitf(_wa, "答えの後に余分な出力があります");
            quitf(_ok, "正解（質問 %d 回）", queries);
        } else {
            std::cout << -1 << std::endl;
            quitf(_wa, "? か ! で始めてください");
        }
    }
}
