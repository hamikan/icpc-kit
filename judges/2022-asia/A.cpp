// ICPC 2022 Asia Yokohama Regional A: Hasty Santa Claus
// n 軒それぞれの訪問日が a_i 以上 b_i 以下で、どの日も訪問が k 軒以下かを確かめる。
#include "testlib.h"
#include <vector>

static int n, k;
static std::vector<int> a, b;

// 訪問計画を読んで条件を確かめる（ans から読むときの誤りは _fail になる）
static void readPlan(InStream& in, const char* who) {
    std::vector<int> count(32, 0);
    for (int i = 0; i < n; i++) {
        int day = in.readInt(1, 31, "day");
        if (day < a[i] || b[i] < day)
            in.quitf(_wa, "%s: 家 %d の訪問日 %d が %d 日〜%d 日の範囲外です", who, i + 1, day, a[i], b[i]);
        if (++count[day] > k) in.quitf(_wa, "%s: %d 日の訪問が %d 軒を超えます", who, day, k);
    }
}

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    n = inf.readInt();
    k = inf.readInt();
    a.resize(n);
    b.resize(n);
    for (int i = 0; i < n; i++) {
        a[i] = inf.readInt();
        b[i] = inf.readInt();
    }
    readPlan(ans, "想定解");
    readPlan(ouf, "出力");
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "正解");
}
