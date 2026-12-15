// ICPC 2026 Asia Yokohama Regional D: Order by Exclusive OR
// n を送り、「query x」（0 ≦ x < 2^32、6000 回まで）に a_i xor x が最小になる i を返す。
// 「answer p_1 ... p_n」が 1〜n の順列で a_{p_1} < ... < a_{p_n} かを確かめる。答えた後に余分な出力があれば不正解。
// query / answer の大文字・小文字は区別しない（公式のインタラクターに合わせる）。
#include "testlib.h"
#include <string>
#include <vector>

static const int QUERY_LIMIT = 6000;

int main(int argc, char* argv[]) {
    registerInteraction(argc, argv);
    int n = inf.readInt();
    std::vector<long long> a(n);
    for (auto& v : a) v = inf.readLong();
    std::cout << n << std::endl;
    int queries = 0;
    while (true) {
        std::string op = lowerCase(ouf.readToken());
        if (op == "query") {
            if (++queries > QUERY_LIMIT) quitf(_wa, "質問が %d 回を超えました", QUERY_LIMIT);
            long long x = ouf.readLong(0, (1LL << 32) - 1, "x");
            int best = 0;
            for (int i = 1; i < n; i++)
                if ((a[i] ^ x) < (a[best] ^ x)) best = i;
            std::cout << best + 1 << std::endl;
        } else if (op == "answer") {
            std::vector<int> p(n);
            std::vector<char> used(n + 1, 0);
            for (int i = 0; i < n; i++) {
                p[i] = ouf.readInt(1, n, "p");
                if (used[p[i]]) quitf(_wa, "%d が2回現れます", p[i]);
                used[p[i]] = 1;
            }
            for (int i = 0; i + 1 < n; i++)
                if (a[p[i] - 1] >= a[p[i + 1] - 1]) quitf(_wa, "%d 番目と %d 番目が小さい順になっていません", i + 1, i + 2);
            if (!ouf.seekEof()) quitf(_wa, "答えの後に余分な出力があります");
            tout << queries << std::endl;
            quitf(_ok, "正解（質問 %d 回）", queries);
        } else {
            quitf(_wa, "query か answer を出力してください（%s が出力されました）", op.c_str());
        }
    }
}
