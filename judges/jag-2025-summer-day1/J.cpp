// JAG 夏合宿 2025 Day1 J: Billion Tree
// 解答の木（2 ≤ N ≤ 65、辺の重み 0〜10^9）を読み、Q = 10000 個の x を 1 つずつ送って、K 本（1 ≤ K ≤ 5）のパスの重みの和が x か確かめる。
// 送る x は公式のインタラクターと同じ: 1〜10^6 で 5 本以下のパスの和にできない最小の数（あれば）、10^9 から下に 3333 個、
// 残りは入力のケース番号を種にした乱数（xorshift）。
#include "testlib.h"
#include <algorithm>
#include <bitset>
#include <csignal>
#include <iostream>
#include <numeric>
#include <vector>

static const int MAX_N = 65;
static const long long MAX_W = 1000000000LL;
static const int MAX_K = 5;
static const int MAX_Q = 10000;
static const long long MAX_X = 1000000000LL;
static const int SMALL = 1000000;  // 和にできない数を探す範囲

static std::bitset<SMALL + 1> reach, nextReach;

int main(int argc, char* argv[]) {
    registerInteraction(argc, argv);
    signal(SIGPIPE, SIG_IGN);  // 解答が先に終了していても、書き込みで落ちずに判定を続ける
    long long caseNumber = inf.readLong();

    // 木を読む
    int n = ouf.readInt();
    if (n < 2 || n > MAX_N) quitf(_wa, "N = %d が範囲 [2, %d] の外です", n, MAX_N);
    std::vector<std::vector<std::pair<int, long long> > > adj(n);
    std::vector<int> parent(n);
    std::iota(parent.begin(), parent.end(), 0);
    auto find = [&](int x) {
        while (parent[x] != x) x = parent[x] = parent[parent[x]];
        return x;
    };
    for (int i = 0; i < n - 1; i++) {
        int a = ouf.readInt();
        int b = ouf.readInt();
        long long c = ouf.readLong();
        if (a < 1 || a > n || b < 1 || b > n) quitf(_wa, "%d 本目の辺の頂点番号が範囲外です", i + 1);
        if (c < 0 || c > MAX_W) quitf(_wa, "%d 本目の辺の重み %lld が範囲 [0, 10^9] の外です", i + 1, c);
        a--, b--;
        if (find(a) == find(b)) quitf(_wa, "木ではありません（%d 本目の辺で閉路ができます）", i + 1);
        parent[find(a)] = find(b);
        adj[a].push_back(std::make_pair(b, c));
        adj[b].push_back(std::make_pair(a, c));
    }
    // 全頂点間の距離
    std::vector<std::vector<long long> > dist(n, std::vector<long long>(n, -1));
    for (int s = 0; s < n; s++) {
        std::vector<int> stack(1, s);
        dist[s][s] = 0;
        while (!stack.empty()) {
            int v = stack.back();
            stack.pop_back();
            for (auto& e : adj[v])
                if (dist[s][e.first] < 0) {
                    dist[s][e.first] = dist[s][v] + e.second;
                    stack.push_back(e.first);
                }
        }
    }

    // 送る x を決める（公式と同じ手順）
    std::vector<long long> queries;
    std::vector<long long> weights;
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++)
            if (dist[i][j] <= SMALL) weights.push_back(dist[i][j]);
    std::sort(weights.begin(), weights.end());
    weights.erase(std::unique(weights.begin(), weights.end()), weights.end());
    reach.reset();
    reach[0] = 1;
    for (int round = 0; round < MAX_K; round++) {
        nextReach.reset();
        for (long long w : weights) nextReach |= reach << w;
        std::swap(reach, nextReach);
    }
    for (int x = 1; x <= SMALL; x++)
        if (!reach[x]) {
            queries.push_back(x);
            break;
        }
    for (int i = 0; i < MAX_Q / 3; i++) queries.push_back(MAX_X - i);
    unsigned int state = (unsigned int)caseNumber * 252521U;
    while ((int)queries.size() < MAX_Q) {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        queries.push_back((long long)state % MAX_X + 1);
    }

    std::cout << MAX_Q << std::endl;
    for (int qi = 0; qi < MAX_Q; qi++) {
        long long x = queries[qi];
        std::cout << x << std::endl;
        int k = ouf.readInt();
        if (k < 1 || k > MAX_K) quitf(_wa, "%d 個目の x = %lld: K = %d が範囲 [1, 5] の外です", qi + 1, x, k);
        long long sum = 0;
        for (int j = 0; j < k; j++) {
            int u = ouf.readInt();
            int v = ouf.readInt();
            if (u < 1 || u > n || v < 1 || v > n) quitf(_wa, "%d 個目の x = %lld: 頂点番号が範囲外です", qi + 1, x);
            sum += dist[u - 1][v - 1];
        }
        if (sum != x) quitf(_wa, "%d 個目の x = %lld: パスの重みの和が %lld です", qi + 1, x, sum);
    }
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "%d 個すべて正解", MAX_Q);
}
