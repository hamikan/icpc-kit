// JAG 模擬地区予選 2005 D: Divisor is the Conqueror
// 各ケースで "No" か、手札を全部使う出し方（各カードの数がそれまでに出したカードの和を割り切る）を確かめる。
#include "testlib.h"
#include <string>
#include <vector>

// 出し方 order が、手札 cards に対して条件を満たすか
static bool valid(const std::vector<int>& cards, const std::vector<long long>& order, std::string& why) {
    std::vector<int> left(14, 0);
    for (int c : cards) left[c]++;
    long long sum = 0;
    for (size_t i = 0; i < order.size(); i++) {
        long long c = order[i];
        if (c < 1 || c > 13) { why = format("%d 枚目のカード %lld はありえません", (int)i + 1, c); return false; }
        if (left[c] == 0) { why = format("%d 枚目のカード %lld は手札に残っていません", (int)i + 1, c); return false; }
        if (sum % c != 0) { why = format("%d 枚目のカード %lld がそれまでの和 %lld を割り切りません", (int)i + 1, c, sum); return false; }
        left[c]--;
        sum += c;
    }
    return true;
}

// トークンを整数として読む（符号つき 10 進、先頭の 0 は不可）
static bool parseInt(const std::string& s, long long& value) {
    size_t i = (s.size() > 1 && s[0] == '-') ? 1 : 0;
    if (i == s.size() || s.size() - i > 18) return false;
    if (s[i] == '0' && s.size() - i > 1) return false;
    value = 0;
    for (size_t j = i; j < s.size(); j++) {
        if (s[j] < '0' || s[j] > '9') return false;
        value = value * 10 + (s[j] - '0');
    }
    if (i == 1) value = -value;
    return true;
}

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    int tc = 0;
    while (true) {
        int n = inf.readInt();
        if (n == 0) break;
        tc++;
        std::vector<int> cards(n);
        for (int i = 0; i < n; i++) cards[i] = inf.readInt();

        std::string why;
        std::string first = ans.readToken();
        bool juryNo = first == "No";
        if (!juryNo) {
            std::vector<long long> order(n);
            if (!parseInt(first, order[0])) quitf(_fail, "想定解の形式が不正（ケース %d）", tc);
            for (int i = 1; i < n; i++) order[i] = ans.readLong();
            if (!valid(cards, order, why)) quitf(_fail, "想定解の出し方が不正（ケース %d）: %s", tc, why.c_str());
        }

        std::string token = ouf.readToken();
        if (token == "No") {
            if (!juryNo) quitf(_wa, "ケース %d: 勝てる出し方があります", tc);
            continue;
        }
        std::vector<long long> order(n);
        if (!parseInt(token, order[0])) quitf(_wa, "ケース %d: No か整数の列を出力してください", tc);
        for (int i = 1; i < n; i++) order[i] = ouf.readLong();
        if (!valid(cards, order, why)) quitf(_wa, "ケース %d: %s", tc, why.c_str());
        if (juryNo) quitf(_fail, "ケース %d: 想定解は No なのに勝てる出し方があります", tc);
    }
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "%d ケースすべて正解", tc);
}
