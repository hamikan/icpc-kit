// ICPC 2025 Asia Yokohama Regional F: Astral Geometry
// n と各星の原点からの距離の2乗を送り、「measure i j」（1 ≦ i, j ≦ n、i ≠ j、300 回まで）に星 i, j の距離の2乗を返す。
// 「answer」の後の n(n-1)/2 個の整数がすべての組の距離の2乗と一致するかを確かめる。答えた後に余分な出力があれば不正解。
#include "testlib.h"
#include <string>
#include <vector>

static const int MEASURE_LIMIT = 300;

int main(int argc, char* argv[]) {
    registerInteraction(argc, argv);
    int n = inf.readInt();
    std::vector<long long> x(n), y(n), z(n);
    for (int i = 0; i < n; i++) {
        x[i] = inf.readInt();
        y[i] = inf.readInt();
        z[i] = inf.readInt();
    }
    auto squared = [&](int i, int j) {
        long long dx = x[i] - x[j], dy = y[i] - y[j], dz = z[i] - z[j];
        return dx * dx + dy * dy + dz * dz;
    };
    std::cout << n << std::endl;
    for (int i = 0; i < n; i++) std::cout << (i ? " " : "") << x[i] * x[i] + y[i] * y[i] + z[i] * z[i];
    std::cout << std::endl;

    int measures = 0;
    while (true) {
        std::string op = ouf.readToken();
        if (op == "measure") {
            if (++measures > MEASURE_LIMIT) quitf(_wa, "測定が %d 回を超えました", MEASURE_LIMIT);
            int i = ouf.readInt(1, n, "i");
            int j = ouf.readInt(1, n, "j");
            if (i == j) quitf(_wa, "同じ星 %d どうしは測定できません", i);
            std::cout << squared(i - 1, j - 1) << std::endl;
        } else if (op == "answer") {
            for (int i = 0; i < n; i++)
                for (int j = i + 1; j < n; j++) {
                    long long d = ouf.readLong();
                    if (d != squared(i, j))
                        quitf(_wa, "星 %d と %d の距離の2乗は %lld ではなく %lld です", i + 1, j + 1, d, squared(i, j));
                }
            if (!ouf.seekEof()) quitf(_wa, "答えの後に余分な出力があります");
            tout << measures << std::endl;
            quitf(_ok, "正解（測定 %d 回）", measures);
        } else {
            quitf(_wa, "measure か answer を出力してください（%s が出力されました）", op.c_str());
        }
    }
}
