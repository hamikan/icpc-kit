// JAG 冬合宿 2007 Day3 A: Optimization of Combinatorial Circuits
// 各ケースで "Case k:" に続く行（0/1/- の長さ N のパターン）を読み、出力 1 にすべき入力をすべて覆い、出力 0 にすべき入力を覆わないかと、
// 行数と 0/1 の個数が最適（想定解と同じ。行数が先、同じなら 0/1 の個数）かを確かめる。ケースの区切りは次の "Case"。
#include "testlib.h"
#include <string>
#include <vector>

// パターンが表す入力の集合（2^N ビットの表）。形式が不正なら false
static bool cover(const std::string& pattern, int n, std::vector<char>& covered) {
    if ((int)pattern.size() != n) return false;
    int value = 0, mask = 0;
    for (char c : pattern) {
        if (c != '0' && c != '1' && c != '-') return false;
        value = value * 2 + (c == '1');
        mask = mask * 2 + (c != '-');
    }
    for (int input = 0; input < (1 << n); input++) {
        if ((input & mask) == value) covered[input] = 1;
    }
    return true;
}

struct Answer {
    int rows = 0, bits = 0;
};

// tokens[pos] から "Case k:" と次の "Case" までのパターンを読み、条件を満たすか確かめる
static Answer readCase(const std::vector<std::string>& tokens, size_t& pos, int tc, int n, const std::vector<char>& spec, TResult bad) {
    const char* who = (bad == _fail) ? "想定解" : "出力";
    if (pos + 1 >= tokens.size() || tokens[pos] != "Case" || tokens[pos + 1] != format("%d:", tc))
        quitf(bad, "ケース %d: %s に \"Case %d:\" がありません", tc, who, tc);
    pos += 2;
    Answer result;
    std::vector<char> covered(1 << n, 0);
    while (pos < tokens.size() && tokens[pos] != "Case") {
        const std::string& pattern = tokens[pos++];
        if (!cover(pattern, n, covered)) quitf(bad, "ケース %d: %s のパターン \"%s\" が不正です", tc, who, pattern.c_str());
        result.rows++;
        for (char c : pattern) result.bits += (c != '-');
    }
    for (int input = 0; input < (1 << n); input++) {
        if (spec[input] == '1' && !covered[input]) quitf(bad, "ケース %d: %s は出力 1 にすべき入力を覆っていません", tc, who);
        if (spec[input] == '0' && covered[input]) quitf(bad, "ケース %d: %s は出力 0 にすべき入力を覆っています", tc, who);
    }
    return result;
}

static std::vector<std::string> readAll(InStream& stream) {
    std::vector<std::string> tokens;
    while (!stream.seekEof()) tokens.push_back(stream.readToken());
    return tokens;
}

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    std::vector<std::string> jury = readAll(ans), got = readAll(ouf);
    size_t juryPos = 0, gotPos = 0;
    int tc = 0;
    while (true) {
        int n = inf.readInt();
        int m = inf.readInt();
        if (n == 0 && m == 0) break;
        tc++;
        // spec: 入力ごとに '1'（1 にすべき）、'x'（どちらでもよい）、'0'（0 にすべき）
        std::vector<char> spec(1 << n, '0');
        for (int i = 0; i < m; i++) {
            std::string pattern = inf.readToken();
            std::string value = inf.readToken();
            std::vector<char> covered(1 << n, 0);
            if (!cover(pattern, n, covered) || (value != "1" && value != "x")) quitf(_fail, "ケース %d: 入力が不正です", tc);
            for (int input = 0; input < (1 << n); input++) {
                if (!covered[input]) continue;
                if (value == "1") spec[input] = '1';
                else if (spec[input] == '0') spec[input] = 'x';
            }
        }
        Answer best = readCase(jury, juryPos, tc, n, spec, _fail);
        Answer mine = readCase(got, gotPos, tc, n, spec, _wa);
        if (mine.rows > best.rows) quitf(_wa, "ケース %d: 行数が最小ではありません（%d > %d）", tc, mine.rows, best.rows);
        if (mine.rows < best.rows) quitf(_fail, "ケース %d: 想定解より行数の少ない答えが出力されました", tc);
        if (mine.bits > best.bits) quitf(_wa, "ケース %d: 0/1 の個数が最小ではありません（%d > %d）", tc, mine.bits, best.bits);
        if (mine.bits < best.bits) quitf(_fail, "ケース %d: 想定解より 0/1 の少ない答えが出力されました", tc);
    }
    if (gotPos != got.size()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "%d ケースすべて正解", tc);
}
