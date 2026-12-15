// ICPC 2025 国内予選 E: 航路廃止
// 各テストケースで yes / no（小文字のみ）が想定解と一致するかと、yes なら星 2〜n を1回ずつ並べた訪問順で、
// k 番目（0 始まり）に訪れる星は、親の星をすでに訪れていて、航路の期限が k 以上かを確かめる
// （訪れた星へはワープで時間を使わず移れるので、k 番目の星へは時刻 k に出発して時刻 k+1 に着く）。
#include "testlib.h"
#include <string>
#include <vector>

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    int tc = 0;
    while (true) {
        int n = inf.readInt();
        if (n == 0) break;
        tc++;
        std::vector<int> parent(n + 1, 0), deadline(n + 1, 0);
        for (int i = 2; i <= n; i++) {
            parent[i] = inf.readInt();
            deadline[i] = inf.readInt();
        }

        // 訪問順を読んで確かめる（ans から読むときの誤りは _fail になる）
        auto readOrder = [&](InStream& in, const char* who) {
            std::vector<char> visited(n + 1, 0);
            visited[1] = 1;
            for (int k = 0; k < n - 1; k++) {
                int v = in.readInt(2, n, "v");
                if (visited[v]) in.quitf(_wa, "%s: テストケース %d で星 %d を2回訪れています", who, tc, v);
                if (!visited[parent[v]]) in.quitf(_wa, "%s: テストケース %d で星 %d の前に星 %d を訪れていません", who, tc, v, parent[v]);
                if (deadline[v] < k)
                    in.quitf(_wa, "%s: テストケース %d で星 %d への航路の期限 %d を過ぎています（時刻 %d）", who, tc, v, deadline[v], k);
                visited[v] = 1;
            }
        };

        std::string jury = ans.readToken();
        if (jury != "yes" && jury != "no") quitf(_fail, "想定解の形式が不正です（テストケース %d）", tc);
        if (jury == "yes") readOrder(ans, "想定解");

        std::string verdict = ouf.readToken();
        if (verdict != "yes" && verdict != "no") quitf(_wa, "テストケース %d: yes か no を出力してください", tc);
        if (verdict == "yes") {
            readOrder(ouf, "出力");
            if (jury == "no") quitf(_fail, "テストケース %d: 想定解は no なのにすべて訪れる順があります", tc);
        } else if (jury == "yes") {
            quitf(_wa, "テストケース %d: すべての航路を乗り尽くす順があります", tc);
        }
    }
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "%d テストケースすべて正解", tc);
}
