// JAG 夏合宿 2026 Day2 G: Longest Path on DAG
// 最初に N と S を送る。「in u T」「out u T」（u は黒、T は白だけを 1 にした長さ N の 0/1 列、合わせて 15000 回まで）に、
// T の中に辺 (v, u)（out なら (u, v)）がある白 v があれば 1、なければ 0 を返す。不正な質問や回数オーバーは不正解。
// 「! k v_1 ... v_k」が隠されたグラフの有向路で、k が最長路の頂点数と等しければ正解。
#include "testlib.h"
#include <algorithm>
#include <csignal>
#include <iostream>
#include <string>
#include <vector>

static const int MAX_QUERIES = 15000;

int main(int argc, char* argv[]) {
    registerInteraction(argc, argv);
    signal(SIGPIPE, SIG_IGN);  // 解答が先に終了していても、書き込みで落ちずに判定を続ける
    int n = inf.readInt();
    std::vector<int> color(n);
    for (int i = 0; i < n; i++) color[i] = inf.readInt();
    std::vector<std::string> adj(n);
    for (int i = 0; i < n; i++) {
        adj[i] = inf.readToken();
        if ((int)adj[i].size() != n) quitf(_fail, "入力の隣接行列が不正です");
        for (int j = 0; j < n; j++)
            if (adj[i][j] == '1' && !(i < j && color[i] != color[j])) quitf(_fail, "入力のグラフが条件を満たしません");
    }
    // 最長路の頂点数
    std::vector<int> dp(n, 1);
    for (int u = 0; u < n; u++)
        for (int v = u + 1; v < n; v++)
            if (adj[u][v] == '1') dp[v] = std::max(dp[v], dp[u] + 1);
    const int longest = *std::max_element(dp.begin(), dp.end());

    std::cout << n << std::endl;
    for (int i = 0; i < n; i++) std::cout << color[i] << (i + 1 < n ? " " : "\n");
    std::cout << std::flush;

    int queries = 0;
    while (true) {
        std::string command = ouf.readToken();
        if (command == "in" || command == "out") {
            if (++queries > MAX_QUERIES) quitf(_wa, "質問が %d 回を超えました", MAX_QUERIES);
            int u = ouf.readInt();
            std::string t = ouf.readToken();
            if (u < 1 || u > n || color[u - 1] != 1) quitf(_wa, "質問の頂点 %d が黒い頂点ではありません", u);
            if ((int)t.size() != n) quitf(_wa, "質問の文字列の長さが N ではありません");
            for (int v = 0; v < n; v++) {
                if (t[v] != '0' && t[v] != '1') quitf(_wa, "質問の文字列に 0 と 1 以外の文字があります");
                if (t[v] == '1' && color[v] != 0) quitf(_wa, "質問の集合に白くない頂点 %d があります", v + 1);
            }
            u--;
            int result = 0;
            for (int v = 0; v < n; v++)
                if (t[v] == '1' && (command == "in" ? adj[v][u] : adj[u][v]) == '1') result = 1;
            std::cout << result << std::endl;
        } else if (command == "!") {
            int k = ouf.readInt();
            if (k < 1 || k > n) quitf(_wa, "k = %d が範囲 [1, %d] の外です", k, n);
            std::vector<int> path(k);
            for (int i = 0; i < k; i++) {
                path[i] = ouf.readInt();
                if (path[i] < 1 || path[i] > n) quitf(_wa, "路の頂点番号 %d が範囲外です", path[i]);
                path[i]--;
            }
            for (int i = 0; i + 1 < k; i++)
                if (adj[path[i]][path[i + 1]] != '1') quitf(_wa, "%d 番目と %d 番目の頂点の間に辺がありません", i + 1, i + 2);
            if (k > longest) quitf(_fail, "最長路（%d 頂点）より長い路があります", longest);
            if (k < longest) quitf(_wa, "最長路ではありません（%d 頂点、最長は %d 頂点）", k, longest);
            if (!ouf.seekEof()) quitf(_wa, "答えの後に余分な出力があります");
            quitf(_ok, "正解（質問 %d 回）", queries);
        } else {
            quitf(_wa, "in / out / ! のどれかで始めてください");
        }
    }
}
