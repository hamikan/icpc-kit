// JAG 夏合宿 2007 Day1 D: Goofy Converter
// 各ケースで "Goofy" か、長さ N+M-1 の 0/1 の列 K で、連続する M 個の和が L になるものを確かめる。
#include "testlib.h"
#include <string>
#include <vector>

// k が条件を満たすか。満たさなければ理由を why に入れる
static bool valid(const std::vector<int>& l, int m, const std::string& k, std::string& why) {
    int n = (int)l.size();
    if ((int)k.size() != n + m - 1) { why = format("長さが %d ではありません", n + m - 1); return false; }
    for (char c : k) {
        if (c != '0' && c != '1') { why = "0 と 1 以外の文字があります"; return false; }
    }
    int sum = 0;
    for (int i = 0; i < m; i++) sum += k[i] - '0';
    for (int j = 0; j < n; j++) {
        if (j > 0) sum += (k[j + m - 1] - '0') - (k[j - 1] - '0');
        if (sum != l[j]) { why = format("位置 %d の和が %d ではありません", j, l[j]); return false; }
    }
    return true;
}

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    int tc = 0;
    while (true) {
        int n = inf.readInt();
        int m = inf.readInt();
        if (n == 0 && m == 0) break;
        tc++;
        std::vector<int> l(n);
        for (int i = 0; i < n; i++) l[i] = inf.readInt();

        std::string why;
        std::string jury = ans.readToken();
        bool juryGoofy = jury == "Goofy";
        if (!juryGoofy && !valid(l, m, jury, why)) quitf(_fail, "想定解が不正（ケース %d）: %s", tc, why.c_str());

        std::string got = ouf.readToken();
        if (got == "Goofy") {
            if (!juryGoofy) quitf(_wa, "ケース %d: 条件を満たす列があります", tc);
            continue;
        }
        if (!valid(l, m, got, why)) quitf(_wa, "ケース %d: %s", tc, why.c_str());
        if (juryGoofy) quitf(_fail, "ケース %d: 想定解は Goofy なのに条件を満たす列があります", tc);
    }
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "%d ケースすべて正解", tc);
}
