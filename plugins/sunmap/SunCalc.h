#pragma once

#include <QDateTime>

namespace SunCalc {

struct GeoPoint {
    double latDeg = 0.0;
    double lonDeg = 0.0;
};

GeoPoint subsolarPoint(const QDateTime &utc);
GeoPoint sublunarPoint(const QDateTime &utc);
double solarElevationDeg(double latDeg, double lonDeg, const GeoPoint &sun);

} // namespace SunCalc
