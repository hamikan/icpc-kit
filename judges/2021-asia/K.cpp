// ICPC 2021 Asia Yokohama Regional K: Distributing the Treasure
// 出力した配り方で、どのメンバーも怒らない（自分の取り分の評価が、ほかの人の取り分から自分の評価で最も低い品を
// 1つ除いた評価以上）かを確かめる。配れないときの 0 は、想定解も 0 のときだけ正解。
#include "testlib.h"
#include <algorithm>
#include <vector>

static int n, m;
static std::vector<std::vector<int>> value;  // value[i][j]: メンバー i による品 j の評価（0 始まり）

// 配り方 owner（0 始まり）でだれも怒らないか。怒るメンバーがいればその番号（1 始まり）、いなければ 0
static int angryMember(const std::vector<int>& owner) {
    std::vector<long long> sum(n, 0);
    std::vector<int> least(n, 0);
    std::vector<int> bundles;  // 品をもらったメンバー
    std::vector<char> seen(n, 0);
    for (int j = 0; j < m; j++)
        if (!seen[owner[j]]) {
            seen[owner[j]] = 1;
            bundles.push_back(owner[j]);
        }
    for (int i = 0; i < n; i++) {
        for (int b : bundles) {
            sum[b] = 0;
            least[b] = 1 << 30;
        }
        for (int j = 0; j < m; j++) {
            sum[owner[j]] += value[i][j];
            least[owner[j]] = std::min(least[owner[j]], value[i][j]);
        }
        long long own = seen[i] ? sum[i] : 0;
        for (int b : bundles)
            if (b != i && sum[b] - least[b] > own) return i + 1;
    }
    return 0;
}

// 0 なら空の配列、そうでなければ配り方を読む（ans から読むときの誤りは _fail になる）
static std::vector<int> readDistribution(InStream& in, const char* who) {
    int first = in.readInt(0, n, "x");
    if (first == 0) return {};
    std::vector<int> owner(m);
    owner[0] = first - 1;
    for (int j = 1; j < m; j++) owner[j] = in.readInt(1, n, "x") - 1;
    int angry = angryMember(owner);
    if (angry != 0) in.quitf(_wa, "%s: メンバー %d が怒ります", who, angry);
    return owner;
}

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    n = inf.readInt();
    m = inf.readInt();
    value.assign(n, std::vector<int>(m));
    for (int i = 0; i < n; i++)
        for (int j = 0; j < m; j++) value[i][j] = inf.readInt();

    bool juryPossible = !readDistribution(ans, "想定解").empty();
    bool possible = !readDistribution(ouf, "出力").empty();
    if (!possible && juryPossible) quitf(_wa, "だれも怒らない配り方があります");
    if (possible && !juryPossible) quitf(_fail, "想定解は 0 なのに、だれも怒らない配り方があります");
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "正解");
}
