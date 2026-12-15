// ICPC 2023 Asia Yokohama Regional D: Nested Repetition Compression
// 出力が文法（S ::= R | R S、R ::= 英小文字 | 2〜9 の数字 ( S )）に従い、展開すると入力の文字列になり、
// 長さが想定解と同じ（最短）かを確かめる。
#include "testlib.h"
#include <string>

static std::string original;

// s[pos..] から S を読んで展開する。inside なら対応する ')' で止まる。展開が入力より長くなったら不正解
static std::string expand(InStream& in, const char* who, const std::string& s, size_t& pos, bool inside) {
    std::string result;
    while (pos < s.size()) {
        char c = s[pos++];
        if ('a' <= c && c <= 'z') {
            result += c;
        } else if ('2' <= c && c <= '9') {
            if (pos >= s.size() || s[pos] != '(') in.quitf(_wa, "%s: 数字 %c の後に ( がありません", who, c);
            pos++;
            std::string inner = expand(in, who, s, pos, true);
            if (result.size() + (c - '0') * inner.size() > original.size())
                in.quitf(_wa, "%s: 展開すると入力より長くなります", who);
            for (int i = 0; i < c - '0'; i++) result += inner;
        } else if (c == ')') {
            if (!inside) in.quitf(_wa, "%s: 対応する ( のない ) があります", who);
            if (result.empty()) in.quitf(_wa, "%s: 空の文字列を繰り返しています", who);
            return result;
        } else {
            in.quitf(_wa, "%s: 使えない文字 '%c' があります", who, c);
        }
        if (result.size() > original.size()) in.quitf(_wa, "%s: 展開すると入力より長くなります", who);
    }
    if (inside) in.quitf(_wa, "%s: ) が足りません", who);
    if (result.empty()) in.quitf(_wa, "%s: 空です", who);
    return result;
}

// 表現を読んで、展開すると入力に戻るかを確かめ、その長さを返す（ans から読むときの誤りは _fail になる）
static int readRepresentation(InStream& in, const char* who) {
    std::string s = in.readToken();
    size_t pos = 0;
    if (expand(in, who, s, pos, false) != original) in.quitf(_wa, "%s: 展開しても入力の文字列になりません", who);
    return (int)s.size();
}

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    original = inf.readToken();
    int best = readRepresentation(ans, "想定解");
    int length = readRepresentation(ouf, "出力");
    if (length > best) quitf(_wa, "長さ %d は最短（%d）ではありません", length, best);
    if (length < best) quitf(_fail, "想定解（長さ %d）より短い表現（長さ %d）があります", best, length);
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "正解（長さ %d）", length);
}
