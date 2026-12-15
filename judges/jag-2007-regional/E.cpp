// JAG 模擬地区予選 2007 E: Alice in Foxland
// 各ケースで "Impossible" か、X と Y の共通部分列で C を部分文字列に含む文字列を読み、その長さが最長（想定解と同じ）かを確かめる。
#include "testlib.h"
#include <string>

static bool isSubsequence(const std::string& s, const std::string& t) {
    size_t pos = 0;
    for (char c : t) {
        while (pos < s.size() && s[pos] != c) pos++;
        if (pos == s.size()) return false;
        pos++;
    }
    return true;
}

// z が条件を満たすか。満たさなければ理由を why に入れる
static bool valid(const std::string& x, const std::string& y, const std::string& c, const std::string& z, std::string& why) {
    if (z.find(c) == std::string::npos) { why = "C を含みません"; return false; }
    if (!isSubsequence(x, z)) { why = "X の部分列ではありません"; return false; }
    if (!isSubsequence(y, z)) { why = "Y の部分列ではありません"; return false; }
    return true;
}

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    int tc = 0;
    while (true) {
        std::string x = inf.readToken();
        if (x == "*") break;
        std::string y = inf.readToken();
        std::string c = inf.readToken();
        tc++;

        std::string why;
        std::string jury = ans.readToken();
        bool juryImpossible = jury == "Impossible";
        if (!juryImpossible && !valid(x, y, c, jury, why)) quitf(_fail, "想定解が不正（ケース %d）: %s", tc, why.c_str());

        std::string got = ouf.readToken();
        if (got == "Impossible") {
            if (!juryImpossible) quitf(_wa, "ケース %d: 条件を満たす文字列があります", tc);
            continue;
        }
        if (!valid(x, y, c, got, why)) quitf(_wa, "ケース %d: %s", tc, why.c_str());
        if (juryImpossible) quitf(_fail, "ケース %d: 想定解は Impossible なのに条件を満たす文字列があります", tc);
        if (got.size() < jury.size()) quitf(_wa, "ケース %d: もっと長い文字列があります（%d 文字 < %d 文字）", tc, (int)got.size(), (int)jury.size());
        if (got.size() > jury.size()) quitf(_fail, "ケース %d: 想定解より長い文字列が出力されました", tc);
    }
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "%d ケースすべて正解", tc);
}
