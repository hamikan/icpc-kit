// JAG 模擬地区予選 2006 H: Restriction Enzyme
// 各ケースで、切断箇所の地図（昇順の位置と A/B）が3種類の断片の長さの集合に合い、箇所の数が最小（想定解と同じ）かを確かめる。
#include "testlib.h"
#include <set>
#include <string>
#include <vector>

// 円形の DNA（長さ len）を sites の位置で切ったときの断片の長さの集合
static std::set<int> fragments(const std::vector<int>& sites, int len) {
    std::set<int> result;
    for (size_t i = 0; i < sites.size(); i++) {
        int next = sites[(i + 1) % sites.size()];
        result.insert(((next - sites[i]) % len + len - 1) % len + 1);
    }
    return result;
}

static std::set<int> readSet() {
    int k = inf.readInt();
    std::set<int> s;
    for (int i = 0; i < k; i++) s.insert(inf.readInt());
    return s;
}

// stream から地図を読み、条件を満たすか確かめる。切断箇所の数を返す
static int checkMap(InStream& stream, int len, const std::set<int> expected[3], int tc, TResult bad) {
    const char* who = (bad == _fail) ? "想定解" : "出力";
    long long count = stream.readLong();
    if (count < 1 || count > len) quitf(bad, "ケース %d: %s の切断箇所の数 %lld が不正です", tc, who, count);
    std::vector<int> sites[3];  // A, B, 両方
    long long prev = -1;
    for (int i = 0; i < count; i++) {
        long long pos = stream.readLong();
        std::string type = stream.readToken();
        if (pos < 0 || pos >= len) quitf(bad, "ケース %d: %s の位置 %lld が範囲外です", tc, who, pos);
        if (pos <= prev) quitf(bad, "ケース %d: %s の位置が昇順になっていません", tc, who);
        if (type != "A" && type != "B") quitf(bad, "ケース %d: %s の種類 %s は A でも B でもありません", tc, who, type.c_str());
        prev = pos;
        sites[type == "A" ? 0 : 1].push_back((int)pos);
        sites[2].push_back((int)pos);
    }
    const char* names[3] = {"A", "B", "A+B"};
    for (int k = 0; k < 3; k++) {
        if (fragments(sites[k], len) != expected[k]) quitf(bad, "ケース %d: %s の %s で切った断片の長さが合いません", tc, who, names[k]);
    }
    return (int)count;
}

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    int tc = 0;
    while (true) {
        int len = inf.readInt();
        if (len == 0) break;
        tc++;
        std::set<int> expected[3];
        for (int k = 0; k < 3; k++) expected[k] = readSet();
        int jury = checkMap(ans, len, expected, tc, _fail);
        int got = checkMap(ouf, len, expected, tc, _wa);
        if (got > jury) quitf(_wa, "ケース %d: 切断箇所がもっと少ない地図があります（%d > %d）", tc, got, jury);
        if (got < jury) quitf(_fail, "ケース %d: 想定解より切断箇所が少ない地図が出力されました", tc);
    }
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "%d ケースすべて正解", tc);
}
