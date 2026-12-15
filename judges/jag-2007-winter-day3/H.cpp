// JAG 冬合宿 2007 Day3 H: Two Rings
// 各ケースで "Case k:" と、"No intersection." か2つの交点（緯度 N|S 経度 E|W、小数点以下3桁、負号なし）を読み、
// 交点を単位球上の点にして、想定解の2点と（順不同で）それぞれ距離 1e-4 以内かを確かめる（公式の判定プログラムと同じ基準）。
#include "testlib.h"
#include <cmath>
#include <string>
#include <vector>

struct Point {
    double x, y, z;
};

static Point toPoint(double lat, const std::string& ns, double lon, const std::string& ew) {
    double a = std::min(lat * M_PI / 180.0, M_PI / 2), b = std::min(lon * M_PI / 180.0, M_PI);
    Point p{std::cos(a) * std::cos(b), std::cos(a) * std::sin(b), std::sin(a)};
    if (ns == "S") p.z = -p.z;
    if (ew == "W") p.y = -p.y;
    return p;
}

static bool near(const Point& p, const Point& q) {
    double dx = p.x - q.x, dy = p.y - q.y, dz = p.z - q.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz) <= 1e-4;
}

// 小数点以下ちょうど3桁の、符号のない小数か
static bool fixed3(const std::string& s, double& value) {
    size_t dot = s.find('.');
    if (dot == std::string::npos || dot == 0 || s.size() - dot - 1 != 3) return false;
    for (size_t i = 0; i < s.size(); i++) {
        if (i != dot && (s[i] < '0' || s[i] > '9')) return false;
    }
    value = std::atof(s.c_str());
    return true;
}

// stream から1ケースの答えを読む（交点がなければ空）
static std::vector<Point> readCase(InStream& stream, int tc, bool jury) {
    TResult bad = jury ? _fail : _wa;
    const char* who = jury ? "想定解" : "出力";
    if (stream.readToken() != "Case" || stream.readToken() != format("%d:", tc))
        quitf(bad, "ケース %d: %s に \"Case %d:\" がありません", tc, who, tc);
    std::vector<Point> points;
    std::string first = stream.readToken();
    if (first == "No") {
        if (stream.readToken() != "intersection.") quitf(bad, "ケース %d: %s は \"No intersection.\" ではありません", tc, who);
        return points;
    }
    for (int k = 0; k < 2; k++) {
        std::string latText = k == 0 ? first : stream.readToken();
        std::string ns = stream.readToken();
        std::string lonText = stream.readToken();
        std::string ew = stream.readToken();
        double lat, lon;
        if (jury) {
            lat = std::atof(latText.c_str());
            lon = std::atof(lonText.c_str());
        } else if (!fixed3(latText, lat) || !fixed3(lonText, lon)) {
            quitf(_wa, "ケース %d: 緯度・経度は負号なしで小数点以下3桁で出力してください", tc);
        }
        if (lat < 0 || lat > 90 || lon < 0 || lon > 180 || (ns != "N" && ns != "S") || (ew != "E" && ew != "W"))
            quitf(bad, "ケース %d: %s の座標 \"%s %s %s %s\" が不正です", tc, who, latText.c_str(), ns.c_str(), lonText.c_str(), ew.c_str());
        points.push_back(toPoint(lat, ns, lon, ew));
    }
    return points;
}

int main(int argc, char* argv[]) {
    registerTestlibCmd(argc, argv);
    int t = inf.readInt();
    for (int tc = 1; tc <= t; tc++) {
        std::vector<Point> expected = readCase(ans, tc, true);
        std::vector<Point> got = readCase(ouf, tc, false);
        if (expected.empty() != got.empty())
            quitf(_wa, "ケース %d: %s", tc, expected.empty() ? "交点はありません" : "交点があります");
        if (!expected.empty() &&
            !(near(got[0], expected[0]) && near(got[1], expected[1])) &&
            !(near(got[0], expected[1]) && near(got[1], expected[0])))
            quitf(_wa, "ケース %d: 交点が違います", tc);
    }
    if (!ouf.seekEof()) quitf(_wa, "余分な出力があります");
    quitf(_ok, "%d ケースすべて正解", t);
}
