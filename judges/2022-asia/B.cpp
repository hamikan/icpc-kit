// ICPC 2022 Asia Yokohama Regional B: Interactive Number Guessing
// 「query a」（0 ≦ a < 10^18、75 回まで）に x + a の各桁の和を返し、「answer y」で y = x かを確かめる。
// 答えたあとに余分な出力があれば不正解。
#include "testlib.h"
#include <string>

static const long long LIMIT = 1000000000000000000LL;  // 10^18

static int digitSum(long long v) {
    int s = 0;
    for (; v > 0; v /= 10) s += (int)(v % 10);
    return s;
}

int main(int argc, char* argv[]) {
    registerInteraction(argc, argv);
    long long x = inf.readLong();
    int queries = 0;
    while (true) {
        std::string type = ouf.readToken();
        if (type == "query") {
            if (queries >= 75) quitf(_wa, "質問が 75 回を超えました");
            long long a = ouf.readLong(0, LIMIT - 1, "a");
            queries++;
            std::cout << digitSum(x + a) << std::endl;
        } else if (type == "answer") {
            long long y = ouf.readLong(0, LIMIT - 1, "y");
            if (y != x) quitf(_wa, "答え %lld は誤り（正しくは %lld）", y, x);
            if (!ouf.seekEof()) quitf(_wa, "答えのあとに余分な出力があります");
            tout << queries << std::endl;
            quitf(_ok, "正解（質問 %d 回）", queries);
        } else {
            quitf(_wa, "query か answer を出力してください（%s が出力されました）", type.c_str());
        }
    }
}
