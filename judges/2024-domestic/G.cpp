// ICPC 2024 国内予選 G: 二組のカードセット
// 各データセットで Yes / No（大文字・小文字も区別）が想定解と一致するかと、Yes なら -10^9 以上 10^9 以下の整数列 a, b が
// a_i + b_i = s_i を満たし、a と b が多重集合として一致するかを確かめる。
#include "testlib.h"
#include <algorithm>
#include <string>
#include <vector>

static const int LIMIT = 1000000000;

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    int dataset = 0;
    while (true) {
        int n = inf.readInt();
        if (n == 0) break;
        dataset++;
        std::vector<long long> s(n);
        for (auto& x : s) x = inf.readInt();

        // カードの配り方を読んで確かめる（ans から読むときの誤りは _fail になる）
        auto readCards = [&](InStream& in, const char* who) {
            std::vector<long long> a(n), b(n);
            for (auto& x : a) x = in.readInt(-LIMIT, LIMIT, "a");
            for (auto& x : b) x = in.readInt(-LIMIT, LIMIT, "b");
            for (int i = 0; i < n; i++)
                if (a[i] + b[i] != s[i]) in.quitf(_wa, "%s: データセット %d で a_%d + b_%d が s_%d と違います", who, dataset, i + 1, i + 1, i + 1);
            std::sort(a.begin(), a.end());
            std::sort(b.begin(), b.end());
            if (a != b) in.quitf(_wa, "%s: データセット %d で赤と青のカードの内容が一致しません", who, dataset);
        };

        std::string jury = ans.readToken();
        if (jury != "Yes" && jury != "No") quitf(_fail, "想定解の形式が不正です（データセット %d）", dataset);
        if (jury == "Yes") readCards(ans, "想定解");

        std::string verdict = ouf.readToken();
        if (verdict != "Yes" && verdict != "No") quitf(_wa, "データセット %d: Yes か No を出力してください", dataset);
        if (verdict != jury) quitf(_wa, "データセット %d: %s ではなく %s が正しい答えです", dataset, verdict.c_str(), jury.c_str());
        if (verdict == "Yes") readCards(ouf, "出力");
    }
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "%d データセットすべて正解", dataset);
}
