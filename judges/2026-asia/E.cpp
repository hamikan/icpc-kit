// ICPC 2026 Asia Yokohama Regional E: 01/10 Matching
// 各テストケースで yes / no（大文字・小文字は区別しない）と、yes なら条件を満たす括弧列を確かめる。
#include "testlib.h"
#include <string>
#include <vector>

// 括弧列 b が、a に対して条件（(0,1) の対がちょうど k 個、残りはすべて (1,0)）を満たすか
static bool valid(const std::string& a, int n, int k, const std::string& b) {
    if ((int)b.size() != 2 * n) return false;
    std::vector<int> open;
    int zero_one = 0;
    for (int i = 0; i < 2 * n; i++) {
        if (b[i] == '(') {
            open.push_back(i);
        } else if (b[i] == ')') {
            if (open.empty()) return false;
            int l = open.back();
            open.pop_back();
            if (a[l] == a[i]) return false;  // (0,0) や (1,1) の対は許されない
            if (a[l] == '0') zero_one++;
        } else {
            return false;
        }
    }
    return open.empty() && zero_one == k;
}

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    int t = inf.readInt();
    for (int tc = 1; tc <= t; tc++) {
        int n = inf.readInt();
        int k = inf.readInt();
        std::string a = inf.readToken();

        std::string jury = lowerCase(ans.readToken());
        if (jury != "yes" && jury != "no") quitf(_fail, "想定解の形式が不正（ケース %d）", tc);
        if (jury == "yes" && !valid(a, n, k, ans.readToken())) quitf(_fail, "想定解の括弧列が不正（ケース %d）", tc);

        std::string verdict = lowerCase(ouf.readToken());
        if (verdict != "yes" && verdict != "no") quitf(_wa, "ケース %d: yes か no を出力してください", tc);
        if (verdict == "yes") {
            std::string b = ouf.readToken();
            if (!valid(a, n, k, b)) quitf(_wa, "ケース %d: 括弧列が条件を満たしません", tc);
            if (jury == "no") quitf(_fail, "ケース %d: 想定解は no なのに条件を満たす括弧列があります", tc);
        } else if (jury == "yes") {
            quitf(_wa, "ケース %d: 条件を満たす括弧列があります", tc);
        }
    }
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "%d ケースすべて正解", t);
}
