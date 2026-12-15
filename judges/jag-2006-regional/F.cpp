// JAG 模擬地区予選 2006 F: It Prefokery Pio
// 各ケースで、出力が入力の部分列になっている回文で、長さが最長（想定解と同じ長さ）かを確かめる。
#include "testlib.h"
#include <string>

// t が s の部分列になっている回文か
static bool palindromeSubsequence(const std::string& s, const std::string& t, std::string& why) {
    for (size_t i = 0, j = t.size(); i < j; i++) {
        if (t[i] != t[--j]) { why = "回文ではありません"; return false; }
    }
    size_t pos = 0;
    for (char c : t) {
        while (pos < s.size() && s[pos] != c) pos++;
        if (pos == s.size()) { why = "入力の部分列ではありません"; return false; }
        pos++;
    }
    return true;
}

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    int tc = 0;
    while (!inf.seekEof()) {
        std::string s = inf.readToken();
        tc++;
        std::string why;
        std::string jury = ans.readToken();
        if (!palindromeSubsequence(s, jury, why)) quitf(_fail, "想定解が不正（ケース %d）: %s", tc, why.c_str());

        std::string got = ouf.readToken();
        if (!palindromeSubsequence(s, got, why)) quitf(_wa, "ケース %d: %s", tc, why.c_str());
        if (got.size() < jury.size()) quitf(_wa, "ケース %d: もっと長い回文があります（%d 文字 < %d 文字）", tc, (int)got.size(), (int)jury.size());
        if (got.size() > jury.size()) quitf(_fail, "ケース %d: 想定解より長い回文が出力されました", tc);
    }
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "%d ケースすべて正解", tc);
}
