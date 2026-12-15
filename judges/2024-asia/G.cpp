// ICPC 2024 Asia Yokohama Regional G: Beyond the Former Explorer
// 最初に n を送り、解答が送る向き（^ < v > のどれか1文字）に1マス動かして、そのマスの文字を返す。
// 30000 歩以内に宝（G）のマスに着けば正解。盤の外に出る・不正な出力・宝に着いた後の余分な出力は不正解。
#include "testlib.h"
#include <string>
#include <vector>

static const int STEP_LIMIT = 30000;

int main(int argc, char* argv[]) {
    registerInteraction(argc, argv);
    int n = inf.readInt();
    int size = 2 * n + 1;
    std::vector<std::string> field(size);
    for (auto& row : field) {
        row = inf.readToken();
        if ((int)row.size() != size) quitf(_fail, "入力の盤の大きさが不正です");
    }
    std::cout << n << std::endl;
    int i = n, j = n;
    for (int step = 1; step <= STEP_LIMIT; step++) {
        std::string move = ouf.readToken();
        if (move == "^") i--;
        else if (move == "v") i++;
        else if (move == "<") j--;
        else if (move == ">") j++;
        else quitf(_wa, "%d 歩目: 向きは ^ < v > のどれか1文字です（%s が出力されました）", step, move.c_str());
        if (i < 0 || i >= size || j < 0 || j >= size) quitf(_wa, "%d 歩目: 盤の外に出ました", step);
        std::cout << field[i][j] << std::endl;
        if (field[i][j] == 'G') {
            if (!ouf.seekEof()) quitf(_wa, "宝に着いた後に余分な出力があります");
            tout << step << std::endl;
            quitf(_ok, "%d 歩で宝に着きました", step);
        }
    }
    quitf(_wa, "%d 歩以内に宝に着きませんでした", STEP_LIMIT);
}
