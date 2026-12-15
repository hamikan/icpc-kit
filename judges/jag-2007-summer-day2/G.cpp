// JAG 夏合宿 2007 Day2 G: Repeated Subsequences
// 各ケースで、出力 L を2回つなげた LL が入力の部分列になっていて（S を2つに分けた両方の部分列）、長さが最長（想定解と同じ）かを確かめる。
#include "testlib.h"
#include <string>

// l を2回つなげたものが s の部分列か
static bool repeated(const std::string& s, const std::string& l) {
    if (l.empty()) return false;
    std::string ll = l + l;
    size_t matched = 0;
    for (size_t i = 0; i < s.size() && matched < ll.size(); i++) {
        if (s[i] == ll[matched]) matched++;
    }
    return matched == ll.size();
}

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    int tc = 0;
    while (true) {
        std::string s = inf.readToken();
        if (s == "#END") break;
        tc++;
        std::string jury = ans.readToken();
        if (!repeated(s, jury)) quitf(_fail, "想定解が不正（ケース %d）", tc);

        std::string got = ouf.readToken();
        if (!repeated(s, got)) quitf(_wa, "ケース %d: 繰り返し部分列になっていません", tc);
        if (got.size() < jury.size()) quitf(_wa, "ケース %d: もっと長い繰り返し部分列があります（%d 文字 < %d 文字）", tc, (int)got.size(), (int)jury.size());
        if (got.size() > jury.size()) quitf(_fail, "ケース %d: 想定解より長い繰り返し部分列が出力されました", tc);
    }
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "%d ケースすべて正解", tc);
}
