// JAG 模擬地区予選 2005 E: Reading a Chord
// 各ケースのコード名の集合が想定解と同じか（順番は自由、重複は不可）を確かめる。
#include "testlib.h"
#include <set>
#include <sstream>
#include <string>
#include <vector>

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    int t = inf.readInt();
    for (int tc = 1; tc <= t; tc++) {
        // 想定解は1行に1ケース。空行は読み飛ばす
        std::vector<std::string> jury;
        while (jury.empty()) {
            if (ans.eof()) quitf(_fail, "想定解の行が足りません（ケース %d）", tc);
            std::istringstream line(ans.readLine());
            std::string name;
            while (line >> name) jury.push_back(name);
        }
        std::set<std::string> expected(jury.begin(), jury.end());
        if (expected.size() != jury.size()) quitf(_fail, "想定解に同じコード名が2回あります（ケース %d）", tc);

        std::set<std::string> got;
        for (size_t i = 0; i < jury.size(); i++) {
            std::string name = ouf.readToken();
            if (!got.insert(name).second) quitf(_wa, "ケース %d: %s が2回出力されています", tc, name.c_str());
        }
        if (got != expected) quitf(_wa, "ケース %d: コード名の集合が違います", tc);
    }
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "%d ケースすべて正解", t);
}
