// JAG 冬合宿 2007 Day2 I: Revenge of Voronoi
// 各ケースで "Case k:" と、図に現れる文字ごとの母点（文字 x y、文字の昇順）を読み、
// その母点から作った離散ボロノイ図（マンハッタン距離、同じ距離なら文字が小さい方）が入力の図と一致するかを確かめる。
// 想定解は使わない（答えは複数ありうる）。母点の座標が図の外でも、図が一致すれば正解とする（当時の判定と同じ）。
#include "testlib.h"
#include <set>
#include <string>
#include <vector>

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    int tc = 0;
    while (true) {
        int w = inf.readInt();
        int h = inf.readInt();
        if (w == 0 && h == 0) break;
        tc++;
        std::vector<std::string> map(h);
        std::set<char> letters;
        for (int i = 0; i < h; i++) {
            map[i] = inf.readToken();
            if ((int)map[i].size() != w) quitf(_fail, "ケース %d: 入力の図の幅が W ではありません", tc);
            letters.insert(map[i].begin(), map[i].end());
        }

        std::string header = ouf.readToken();
        std::string number = ouf.readToken();
        if (header != "Case" || number != format("%d:", tc)) quitf(_wa, "ケース %d: \"Case %d:\" がありません", tc, tc);

        // 図に現れる文字の数だけ母点がある（母点のない文字は図に現れず、図にない文字は出力できない）
        std::vector<char> ids;
        std::vector<long long> xs, ys;
        for (size_t k = 0; k < letters.size(); k++) {
            std::string id = ouf.readToken();
            if (id.size() != 1 || id[0] < 'a' || id[0] > 'z') quitf(_wa, "ケース %d: 母点の文字 \"%s\" が英小文字1文字ではありません", tc, id.c_str());
            if (!letters.count(id[0])) quitf(_wa, "ケース %d: 文字 %c は図に現れません", tc, id[0]);
            if (!ids.empty() && ids.back() >= id[0]) quitf(_wa, "ケース %d: 母点が文字の昇順に並んでいません", tc);
            ids.push_back(id[0]);
            xs.push_back(ouf.readInt());
            ys.push_back(ouf.readInt());
        }

        for (int y = 0; y < h; y++) {
            for (int x = 0; x < w; x++) {
                long long best = -1;
                char owner = 0;
                for (size_t k = 0; k < ids.size(); k++) {
                    long long d = std::llabs(x - xs[k]) + std::llabs(y - ys[k]);
                    if (best < 0 || d < best) {  // 同じ距離なら先に見た（文字が小さい）方
                        best = d;
                        owner = ids[k];
                    }
                }
                if (owner != map[y][x]) quitf(_wa, "ケース %d: 画素 (%d, %d) が %c ではなく %c になります", tc, x, y, map[y][x], owner);
            }
        }
    }
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "%d ケースすべて正解", tc);
}
