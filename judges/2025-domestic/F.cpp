// ICPC 2025 国内予選 F: 犬の芸
// 各テストケースで yes / no（小文字のみ）が想定解と一致するかと、yes なら A と B からなる 10000 文字以下の指示の列で、
// どの芸も成功し、最後に皿の並びが目標になるかを確かめる。
#include "testlib.h"
#include <string>

static const int MAX_COMMANDS = 10000;

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    int tc = 0;
    while (true) {
        int n = inf.readInt();
        if (n == 0) break;
        tc++;
        std::string s = inf.readToken();
        std::string target = inf.readToken();

        // 指示の列を読んで試す（ans から読むときの誤りは _fail になる）
        auto readCommands = [&](InStream& in, const char* who) {
            std::string r = in.readToken();
            if ((int)r.size() > MAX_COMMANDS) in.quitf(_wa, "%s: テストケース %d の指示が %d 回を超えます", who, tc, MAX_COMMANDS);
            std::string plates = s;
            for (size_t k = 0; k < r.size(); k++) {
                char c = r[k];
                if (c != 'A' && c != 'B') in.quitf(_wa, "%s: テストケース %d の指示に A, B 以外の文字があります", who, tc);
                // Amy はバナナ (b) をくわえて最初のリンゴ (a) と替え、その右の最初のバナナと替える。Bessie はその逆
                char first = c == 'A' ? 'a' : 'b', second = c == 'A' ? 'b' : 'a';
                size_t i = plates.find(first);
                size_t j = i == std::string::npos ? i : plates.find(second, i + 1);
                if (j == std::string::npos) in.quitf(_wa, "%s: テストケース %d の %d 番目の芸が失敗します", who, tc, (int)k + 1);
                plates[i] = second;
                plates[j] = first;
            }
            if (plates != target) in.quitf(_wa, "%s: テストケース %d で最後の並びが目標と違います", who, tc);
        };

        std::string jury = ans.readToken();
        if (jury != "yes" && jury != "no") quitf(_fail, "想定解の形式が不正です（テストケース %d）", tc);
        if (jury == "yes") readCommands(ans, "想定解");

        std::string verdict = ouf.readToken();
        if (verdict != "yes" && verdict != "no") quitf(_wa, "テストケース %d: yes か no を出力してください", tc);
        if (verdict == "yes") {
            readCommands(ouf, "出力");
            if (jury == "no") quitf(_fail, "テストケース %d: 想定解は no なのに目標にできる指示の列があります", tc);
        } else if (jury == "yes") {
            quitf(_wa, "テストケース %d: 目標にできる指示の列があります", tc);
        }
    }
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "%d テストケースすべて正解", tc);
}
