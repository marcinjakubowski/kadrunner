#include "SunCalc.h"

#include <algorithm>
#include <cmath>

namespace {
constexpr double kPi = 3.14159265358979323846;

double degToRad(double deg)
{
    return deg * kPi / 180.0;
}

double radToDeg(double rad)
{
    return rad * 180.0 / kPi;
}

double fmodPos(double value, double modulus)
{
    double r = std::fmod(value, modulus);
    return r < 0.0 ? r + modulus : r;
}

double wrap180(double deg)
{
    double r = fmodPos(deg + 180.0, 360.0) - 180.0;
    return r;
}

double julianDaysSinceJ2000(const QDateTime &utc)
{
    const double jd = static_cast<double>(utc.toUTC().toMSecsSinceEpoch()) / 86400000.0 + 2440587.5;
    return jd - 2451545.0;
}
} // namespace

namespace SunCalc {

GeoPoint subsolarPoint(const QDateTime &utc)
{
    const double n = julianDaysSinceJ2000(utc);
    const double L = degToRad(fmodPos(280.460 + 0.9856474 * n, 360.0));
    const double g = degToRad(fmodPos(357.528 + 0.9856003 * n, 360.0));
    const double lambda = L + degToRad(1.915 * std::sin(g) + 0.020 * std::sin(2.0 * g));
    const double eps = degToRad(23.439 - 0.0000004 * n);

    const double ra = std::atan2(std::cos(eps) * std::sin(lambda), std::cos(lambda));
    const double dec = std::asin(std::clamp(std::sin(eps) * std::sin(lambda), -1.0, 1.0));
    const double gmstDeg = fmodPos(280.46061837 + 360.98564736629 * n, 360.0);

    return {
        radToDeg(dec),
        wrap180(radToDeg(ra) - gmstDeg),
    };
}

GeoPoint sublunarPoint(const QDateTime &utc)
{
    const double n = julianDaysSinceJ2000(utc);
    const double Lm = fmodPos(218.316 + 13.176396 * n, 360.0);
    const double Mm = degToRad(fmodPos(134.963 + 13.064993 * n, 360.0));
    const double F = degToRad(fmodPos(93.272 + 13.229350 * n, 360.0));

    const double lonM = degToRad(Lm + 6.289 * std::sin(Mm));
    const double latM = degToRad(5.128 * std::sin(F));
    const double eps = degToRad(23.439 - 0.0000004 * n);

    const double x = std::cos(latM) * std::cos(lonM);
    const double y = std::cos(eps) * std::cos(latM) * std::sin(lonM) - std::sin(eps) * std::sin(latM);
    const double z = std::sin(eps) * std::cos(latM) * std::sin(lonM) + std::cos(eps) * std::sin(latM);

    const double ra = std::atan2(y, x);
    const double dec = std::asin(std::clamp(z, -1.0, 1.0));
    const double gmstDeg = fmodPos(280.46061837 + 360.98564736629 * n, 360.0);

    return {
        radToDeg(dec),
        wrap180(radToDeg(ra) - gmstDeg),
    };
}

double solarElevationDeg(double latDeg, double lonDeg, const GeoPoint &sun)
{
    const double phi = degToRad(latDeg);
    const double delta = degToRad(sun.latDeg);
    const double dLon = degToRad(lonDeg - sun.lonDeg);
    const double sinElev = std::sin(phi) * std::sin(delta) + std::cos(phi) * std::cos(delta) * std::cos(dLon);
    return radToDeg(std::asin(std::clamp(sinElev, -1.0, 1.0)));
}

} // namespace SunCalc
