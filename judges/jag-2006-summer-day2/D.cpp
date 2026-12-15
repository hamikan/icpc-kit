// JAG 夏合宿 2006 Day2 D: International Party
// 各ケースで "Impossible" か、言語の数 L（1〜5）と L 個の言語を読み、その言語だけで全員が（通訳を介して）話せるか、L が最小（想定解と同じ）かを確かめる。
#include "testlib.h"
#include <map>
#include <numeric>
#include <set>
#include <string>
#include <vector>

struct Party {
    std::set<std::string> languages;
    std::vector<std::set<std::string>> students;
};

// 選んだ言語だけで全員がつながるか
static bool connected(const Party& party, const std::vector<std::string>& chosen) {
    int m = (int)party.students.size();
    std::vector<int> parent(m);
    std::iota(parent.begin(), parent.end(), 0);
    auto find = [&](int v) {
        while (parent[v] != v) v = parent[v] = parent[parent[v]];
        return v;
    };
    std::vector<int> speaks(m, 0);
    for (const std::string& language : chosen) {
        int first = -1;
        for (int i = 0; i < m; i++) {
            if (!party.students[i].count(language)) continue;
            speaks[i] = 1;
            if (first < 0) first = i;
            else parent[find(i)] = find(first);
        }
    }
    for (int i = 0; i < m; i++) {
        if (!speaks[i] || find(i) != find(0)) return false;
    }
    return true;
}

// トークンを整数として読む（符号つき 10 進、先頭の 0 は不可）
static bool parseInt(const std::string& s, long long& value) {
    size_t i = (s.size() > 1 && s[0] == '-') ? 1 : 0;
    if (i == s.size() || s.size() - i > 18) return false;
    if (s[i] == '0' && s.size() - i > 1) return false;
    value = 0;
    for (size_t j = i; j < s.size(); j++) {
        if (s[j] < '0' || s[j] > '9') return false;
        value = value * 10 + (s[j] - '0');
    }
    if (i == 1) value = -value;
    return true;
}

// stream から答えを読む。Impossible なら 0、そうでなければ言語の数を返す
static int readAnswer(InStream& stream, const Party& party, int tc, TResult bad) {
    const char* who = (bad == _fail) ? "想定解" : "出力";
    std::string first = stream.readToken();
    if (first == "Impossible") return 0;
    long long count;
    if (!parseInt(first, count)) quitf(bad, "ケース %d: %s は Impossible か言語の数でなければなりません", tc, who);
    if (count < 1 || count > 5) quitf(bad, "ケース %d: %s の言語の数 %lld は 1 以上 5 以下でなければなりません", tc, who, count);
    std::vector<std::string> chosen;
    std::set<std::string> seen;
    for (int i = 0; i < count; i++) {
        std::string language = stream.readToken();
        if (!party.languages.count(language)) quitf(bad, "ケース %d: %s の %s は言語の一覧にありません", tc, who, language.c_str());
        if (!seen.insert(language).second) quitf(bad, "ケース %d: %s で %s が2回出てきます", tc, who, language.c_str());
        chosen.push_back(language);
    }
    if (!connected(party, chosen)) quitf(bad, "ケース %d: %s の言語では全員が話せません", tc, who);
    return (int)count;
}

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    int tc = 0;
    while (true) {
        int n = inf.readInt();
        int m = inf.readInt();
        if (n == 0 && m == 0) break;
        tc++;
        Party party;
        for (int i = 0; i < n; i++) party.languages.insert(inf.readToken());
        party.students.resize(m);
        for (int i = 0; i < m; i++) {
            int k = inf.readInt();
            for (int j = 0; j < k; j++) party.students[i].insert(inf.readToken());
        }
        int jury = readAnswer(ans, party, tc, _fail);
        int got = readAnswer(ouf, party, tc, _wa);
        if (jury > 0 && got == 0) quitf(_wa, "ケース %d: %d 個の言語で話せます", tc, jury);
        if (jury > 0 && got > jury) quitf(_wa, "ケース %d: 言語の数が最小ではありません（%d > %d）", tc, got, jury);
        if (got > 0 && (jury == 0 || got < jury)) quitf(_fail, "ケース %d: 想定解よりよい答えが出力されました", tc);
    }
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "%d ケースすべて正解", tc);
}
