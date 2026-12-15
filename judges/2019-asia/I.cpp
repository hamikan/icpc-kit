// ICPC 2019 Asia Yokohama Regional I: One-Way Conveyors
// Yes / No（大文字・小文字も区別）が想定解と一致するかと、Yes なら m 本のコンベアの向きがちょうど入力のコンベアを
// 重複・漏れなく指定していて、その向きで要求された移送がすべてできるかを確かめる。
#include "testlib.h"
#include <algorithm>
#include <cstdint>
#include <set>
#include <string>
#include <utility>
#include <vector>

static int n, m, k;
static std::set<std::pair<int, int>> conveyors;  // (小さい番号, 大きい番号)
static std::vector<std::pair<int, int>> transfers;

// 向きの指定を m 行読み、すべての移送ができるかを確かめる（ans から読むときの誤りは _fail になる）
static void readDirections(InStream& in, const char* who) {
    std::set<std::pair<int, int>> used;
    std::vector<std::vector<int>> graph(n + 1);
    for (int i = 0; i < m; i++) {
        int x = in.readInt(1, n, "x");
        int y = in.readInt(1, n, "y");
        std::pair<int, int> key(std::min(x, y), std::max(x, y));
        if (!conveyors.count(key)) in.quitf(_wa, "%s: %d %d を結ぶコンベアはありません", who, x, y);
        if (!used.insert(key).second) in.quitf(_wa, "%s: コンベア %d %d が重複しています", who, x, y);
        graph[x].push_back(y);
    }

    // 強連結成分分解（反復版の Tarjan）。成分番号は終点側から順に振られる
    std::vector<int> order(n + 1, -1), low(n + 1, 0), comp(n + 1, -1), stack, iter(n + 1, 0);
    std::vector<char> onStack(n + 1, 0);
    int visited = 0, comps = 0;
    for (int s = 1; s <= n; s++) {
        if (order[s] != -1) continue;
        std::vector<int> call{s};
        order[s] = low[s] = visited++;
        stack.push_back(s);
        onStack[s] = 1;
        while (!call.empty()) {
            int v = call.back();
            if (iter[v] < (int)graph[v].size()) {
                int w = graph[v][iter[v]++];
                if (order[w] == -1) {
                    order[w] = low[w] = visited++;
                    stack.push_back(w);
                    onStack[w] = 1;
                    call.push_back(w);
                } else if (onStack[w]) {
                    low[v] = std::min(low[v], order[w]);
                }
                continue;
            }
            call.pop_back();
            if (!call.empty()) low[call.back()] = std::min(low[call.back()], low[v]);
            if (low[v] == order[v]) {
                while (true) {
                    int w = stack.back();
                    stack.pop_back();
                    onStack[w] = 0;
                    comp[w] = comps;
                    if (w == v) break;
                }
                comps++;
            }
        }
    }

    // 縮約した DAG 上の到達可能性をビット集合で求める（辺は番号の大きい成分から小さい成分へ向かう）
    int words = (comps + 63) / 64;
    std::vector<std::vector<int>> dag(comps);
    for (int v = 1; v <= n; v++)
        for (int w : graph[v])
            if (comp[v] != comp[w]) dag[comp[v]].push_back(comp[w]);
    std::vector<uint64_t> reach((size_t)comps * words, 0);
    for (int c = 0; c < comps; c++) {
        uint64_t* row = &reach[(size_t)c * words];
        row[c / 64] |= 1ULL << (c % 64);
        for (int d : dag[c]) {
            const uint64_t* sub = &reach[(size_t)d * words];
            for (int t = 0; t < words; t++) row[t] |= sub[t];
        }
    }
    for (auto [a, b] : transfers) {
        int ca = comp[a], cb = comp[b];
        if (!((reach[(size_t)ca * words + cb / 64] >> (cb % 64)) & 1))
            in.quitf(_wa, "%s: %d から %d へ移送できません", who, a, b);
    }
}

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    n = inf.readInt();
    m = inf.readInt();
    for (int i = 0; i < m; i++) {
        int x = inf.readInt();
        int y = inf.readInt();
        conveyors.insert({std::min(x, y), std::max(x, y)});
    }
    k = inf.readInt();
    for (int i = 0; i < k; i++) {
        int a = inf.readInt();
        int b = inf.readInt();
        transfers.push_back({a, b});
    }

    std::string jury = ans.readToken();
    if (jury != "Yes" && jury != "No") quitf(_fail, "想定解の形式が不正です");
    if (jury == "Yes") readDirections(ans, "想定解");

    std::string verdict = ouf.readToken();
    if (verdict != "Yes" && verdict != "No") quitf(_wa, "Yes か No を出力してください");
    if (verdict != jury) quitf(_wa, "%s ではなく %s が正しい答えです", verdict.c_str(), jury.c_str());
    if (verdict == "Yes") readDirections(ouf, "出力");
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "正解（%s）", verdict.c_str());
}
