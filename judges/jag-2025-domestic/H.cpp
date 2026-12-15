// JAG 模擬国内予選 2025 H: 順列の積
// 各データセットで Yes / No（公式どおり大文字・小文字も区別）が想定解と一致するかと、Yes なら r 行 c 列の行列の
// 各行が 0〜c-1 の順列で、各列 j の要素の積を c で割った余りが j になっているかを確かめる。
#include "testlib.h"
#include <string>
#include <vector>

// 行列を読み、条件を満たすか確かめる（満たさなければ stream に応じて不正解または想定解の誤り）
static void readMatrix(InStream& stream, int dataset, int r, int c) {
    std::vector<long long> product(c, 1);
    std::vector<int> seen(c, -1);
    for (int i = 0; i < r; i++) {
        for (int j = 0; j < c; j++) {
            int a = stream.readInt(0, c - 1, "a");
            if (seen[a] == i) stream.quitf(_wa, "データセット %d: %d 行目が順列ではありません", dataset, i + 1);
            seen[a] = i;
            product[j] = product[j] * a % c;
        }
    }
    for (int j = 0; j < c; j++)
        if (product[j] != j)
            stream.quitf(_wa, "データセット %d: 列 %d の積の余りが %lld です", dataset, j, product[j]);
}

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    int ds = 0;
    while (true) {
        int r = inf.readInt();
        int c = inf.readInt();
        if (r == 0 && c == 0) break;
        ds++;

        std::string jury = ans.readToken();
        if (jury != "Yes" && jury != "No") quitf(_fail, "想定解の形式が不正（データセット %d）", ds);
        if (jury == "Yes") readMatrix(ans, ds, r, c);

        std::string verdict = ouf.readToken();
        if (verdict != "Yes" && verdict != "No") quitf(_wa, "データセット %d: Yes か No を出力してください", ds);
        if (verdict == "Yes") {
            readMatrix(ouf, ds, r, c);
            if (jury == "No") quitf(_fail, "データセット %d: 想定解は No なのに条件を満たす行列があります", ds);
        } else if (jury == "Yes") {
            quitf(_wa, "データセット %d: 条件を満たす行列があります", ds);
        }
    }
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "%d データセットすべて正解", ds);
}
