// JAG 冬合宿 2007 Day2 A: Defend the Nation
// 各ケースで "Case k:" と、"Projectile reaches the land." か "Fire at θ degree(s). Projectile destroyed in t second(s)."
// （θ と t は小数点以下ちょうど6桁）を読む。θ で撃った迎撃弾が時刻 t に砲弾と同じ高さにいて（差 1e-3 以内）、
// 迎撃弾の発射が τ 秒以上後で、砲弾が地面より上にあり、t が最小（想定解より 1e-3 以上遅くない）かを確かめる。
// 基準は公式の判定プログラムと同じだが、θ と t は表示の桁数で丸めた値なので、丸める前にありえた値
// （表示値 ± 0.5×10^-桁数 の範囲）のどれかで条件を満たせばよいとする。
// 公式は表示値そのもので高さの差を見るため、迎撃角が 90 度に近いケースでは、正しい答えを6桁に丸めただけで不正解になる。
#include "testlib.h"
#include <cmath>
#include <string>

struct Case {
    double d, tau, v1, theta1, v2;
};

struct Shot {
    bool fire = false;
    double deg = 0, sec = 0;  // 表示された値
    double degHalf = 0, secHalf = 0;  // 丸めの幅（表示の最後の桁の半分）
};

static const double DEG = M_PI / 180.0;

// 角度 deg（度）で撃った迎撃弾が時刻 t に砲弾の真上・真下にいるときの、迎撃弾の飛行時間と、砲弾・迎撃弾の高さ
struct Geometry {
    double flight, y1, y2;
};

static Geometry compute(const Case& c, double deg, double t) {
    double a1 = c.theta1 * DEG, a2 = deg * DEG;
    double x = c.v1 * std::cos(a1) * t;
    double flight = (c.d - x) / (c.v2 * std::cos(a2));
    return {flight, c.v1 * std::sin(a1) * t - 4.9 * t * t, c.v2 * std::sin(a2) * flight - 4.9 * flight * flight};
}

// (deg, t) が公式と同じ条件をすべて満たすか
static bool satisfies(const Case& c, double deg, double t) {
    if (deg * DEG < -0.001 || deg * DEG > M_PI + 0.001) return false;
    Geometry g = compute(c, deg, t);
    return std::fabs(g.y1 - g.y2) <= 1e-3 && g.flight >= -0.001 && t - c.tau - g.flight >= -0.001 && g.y1 >= -0.001;
}

static double heightDiff(const Case& c, double deg, double t) {
    Geometry g = compute(c, deg, t);
    return g.y1 - g.y2;
}

// 表示値の丸めの範囲内に、条件を満たす (θ, t) があるか
static bool valid(const Case& c, const Shot& s) {
    const int K = 10;
    for (int j = -K; j <= K; j++) {
        double t = s.sec + s.secHalf * j / K;
        double prevDeg = 0, prevDiff = 0;
        for (int i = -K; i <= K; i++) {
            double deg = s.deg + s.degHalf * i / K;
            if (satisfies(c, deg, t)) return true;
            double diff = heightDiff(c, deg, t);
            // 高さの差の符号が変わる区間（間で cos が 0 にならない）は、二分法で差が 0 になる角度を探す
            if (i > -K && std::isfinite(diff) && std::isfinite(prevDiff) && (diff < 0) != (prevDiff < 0) &&
                (std::cos(deg * DEG) > 0) == (std::cos(prevDeg * DEG) > 0)) {
                double lo = prevDeg, hi = deg;
                for (int it = 0; it < 100; it++) {
                    double mid = (lo + hi) / 2;
                    if ((heightDiff(c, mid, t) < 0) == (prevDiff < 0)) lo = mid;
                    else hi = mid;
                }
                if (satisfies(c, lo, t) || satisfies(c, hi, t)) return true;
            }
            prevDeg = deg;
            prevDiff = diff;
        }
    }
    return false;
}

// 数値のトークンを読む。digits > 0 なら小数点以下ちょうど digits 桁を求める。丸めの幅を half に入れる
static bool parseNumber(const std::string& s, int digits, double& value, double& half) {
    size_t start = (!s.empty() && s[0] == '-') ? 1 : 0;
    size_t dot = s.find('.');
    if (dot == std::string::npos || dot == start || dot + 1 == s.size()) return false;
    for (size_t i = start; i < s.size(); i++) {
        if (i != dot && (s[i] < '0' || s[i] > '9')) return false;
    }
    int fraction = (int)(s.size() - dot - 1);
    if (digits > 0 && fraction != digits) return false;
    value = std::atof(s.c_str());
    half = 0.5 * std::pow(10.0, -fraction);
    return true;
}

static void expectWord(InStream& stream, const char* word, int tc, TResult bad, const char* who) {
    std::string got = stream.readToken();
    if (got != word) quitf(bad, "ケース %d: %s に \"%s\" ではなく \"%s\" があります", tc, who, word, got.c_str());
}

static Shot readShot(InStream& stream, int tc, bool jury) {
    TResult bad = jury ? _fail : _wa;
    const char* who = jury ? "想定解" : "出力";
    int digits = jury ? 0 : 6;
    expectWord(stream, "Case", tc, bad, who);
    expectWord(stream, format("%d:", tc).c_str(), tc, bad, who);
    Shot s;
    std::string first = stream.readToken();
    if (first == "Projectile") {
        expectWord(stream, "reaches", tc, bad, who);
        expectWord(stream, "the", tc, bad, who);
        expectWord(stream, "land.", tc, bad, who);
        return s;
    }
    if (first != "Fire") quitf(bad, "ケース %d: %s に \"Fire\" か \"Projectile\" がありません", tc, who);
    s.fire = true;
    expectWord(stream, "at", tc, bad, who);
    if (!parseNumber(stream.readToken(), digits, s.deg, s.degHalf)) quitf(bad, "ケース %d: %s の角度は小数点以下6桁で出力してください", tc, who);
    expectWord(stream, "degree(s).", tc, bad, who);
    expectWord(stream, "Projectile", tc, bad, who);
    expectWord(stream, "destroyed", tc, bad, who);
    expectWord(stream, "in", tc, bad, who);
    if (!parseNumber(stream.readToken(), digits, s.sec, s.secHalf)) quitf(bad, "ケース %d: %s の時間は小数点以下6桁で出力してください", tc, who);
    expectWord(stream, "second(s).", tc, bad, who);
    return s;
}

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    int t = inf.readInt();
    for (int tc = 1; tc <= t; tc++) {
        Case c;
        c.d = inf.readInt();
        c.tau = inf.readInt();
        c.v1 = inf.readInt();
        c.theta1 = inf.readInt();
        c.v2 = inf.readInt();
        Shot jury = readShot(ans, tc, true);
        Shot got = readShot(ouf, tc, false);
        if (jury.fire && !valid(c, jury)) quitf(_fail, "ケース %d: 想定解の迎撃が成り立ちません", tc);
        if (got.fire && !valid(c, got)) quitf(_wa, "ケース %d: その角度と時間では迎撃できません", tc);
        if (!jury.fire || !got.fire) {
            if (jury.fire) quitf(_wa, "ケース %d: 迎撃できます", tc);
            if (got.fire) quitf(_fail, "ケース %d: 想定解は迎撃できないとしていますが、迎撃できる答えが出力されました", tc);
            continue;
        }
        if (got.sec - jury.sec > 0.001) quitf(_wa, "ケース %d: もっと早く迎撃できます", tc);
        if (jury.sec - got.sec > 0.001) quitf(_fail, "ケース %d: 想定解より早く迎撃する答えが出力されました", tc);
    }
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "%d ケースすべて正解", t);
}
