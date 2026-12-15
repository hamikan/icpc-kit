// JAG 夏合宿 2024 Day3 E: Ball Passing
// -1 か、操作回数 K（0 以上 NM 以下）と K 回分の渡すボールの色を読み、各回で持っている色のボールを渡していて、
// 最後に全員が 1 色だけのボールを持つか確かめる。-1 は想定解も -1 のときだけ正解。
#include "testlib.h"
#include <vector>

int n, m;
std::vector<std::vector<int> > initial;  // initial[i][color] = 生徒 i が最初に持つその色のボールの数

// 出力（または想定解）を読んで確かめる。-1 なら false を返す。
static bool readOperations(InStream& stream) {
    int k = stream.readInt();
    if (k == -1) return false;
    if (k < 0 || k > n * m) stream.quitf(_wa, "K = %d が範囲 [0, %d] の外です", k, n * m);
    std::vector<std::vector<int> > count = initial;
    std::vector<int> pass(n);
    for (int op = 1; op <= k; op++) {
        for (int i = 0; i < n; i++) {
            pass[i] = stream.readInt();
            if (pass[i] < 1 || pass[i] > n) stream.quitf(_wa, "%d 回目: 色 %d が範囲 [1, %d] の外です", op, pass[i], n);
            if (count[i][pass[i]] == 0) stream.quitf(_wa, "%d 回目: 生徒 %d は色 %d のボールを持っていません", op, i + 1, pass[i]);
        }
        for (int i = 0; i < n; i++) {
            count[i][pass[i]]--;
            count[(i + 1) % n][pass[i]]++;
        }
    }
    for (int i = 0; i < n; i++) {
        bool single = false;
        for (int c = 1; c <= n; c++)
            if (count[i][c] == m) single = true;
        if (!single) stream.quitf(_wa, "最後に生徒 %d のボールが 1 色になっていません", i + 1);
    }
    return true;
}

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    n = inf.readInt();
    m = inf.readInt();
    initial.assign(n, std::vector<int>(n + 1, 0));
    for (int i = 0; i < n; i++)
        for (int j = 0; j < m; j++) initial[i][inf.readInt()]++;

    bool juryPossible = readOperations(ans);
    bool possible = readOperations(ouf);
    if (!possible && juryPossible) quitf(_wa, "目標の状態にできるのに -1 を出力しました");
    if (possible && !juryPossible) quitf(_fail, "想定解は -1 なのに目標の状態にできています");
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "正解");
}
