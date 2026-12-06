#include "SunMapItem.h"
#include "SunCalc.h"

#include <QDateTime>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QPainter>
#include <QQuickWindow>
#include <QRadialGradient>
#include <QTimeZone>

#include <algorithm>
#include <cmath>
#include <vector>

namespace {
constexpr double kPi = 3.14159265358979323846;
constexpr double kMinLat = -85.0;
constexpr double kMaxLat = 85.0;
constexpr double kLatSpan = kMaxLat - kMinLat;

// sin(-6°), sin(-12°), sin(-18°)
constexpr double kSinCivil = -0.10452846326765347;
constexpr double kSinNautical = -0.20791169081775934;
constexpr double kSinAstro = -0.3090169943749474;

inline double degToRad(double deg)
{
    return deg * kPi / 180.0;
}

inline double normX(double lon)
{
    return (std::clamp(lon, -180.0, 180.0) + 180.0) / 360.0;
}

inline double normY(double lat)
{
    return (kMaxLat - std::clamp(lat, kMinLat, kMaxLat)) / kLatSpan;
}
} // namespace

SunMapItem::SunMapItem(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    setRenderTarget(QQuickPaintedItem::FramebufferObject);
    setAntialiasing(true);
}

void SunMapItem::setLocations(const QVariantList &locations)
{
    if (m_locations == locations) {
        return;
    }
    m_locations = locations;
    update();
    emit locationsChanged();
}

void SunMapItem::setShowMoon(bool show)
{
    if (m_showMoon == show) {
        return;
    }
    m_showMoon = show;
    update();
    emit showMoonChanged();
}

void SunMapItem::setShowPins(bool show)
{
    if (m_showPins == show) {
        return;
    }
    m_showPins = show;
    update();
    emit showPinsChanged();
}

void SunMapItem::setTimestampSecs(qint64 secs)
{
    if (m_timestampSecs == secs) {
        return;
    }
    m_timestampSecs = secs;
    update();
    emit timestampSecsChanged();
}

QPointF SunMapItem::project(double lonDeg, double latDeg, double w, double h) const
{
    return {normX(lonDeg) * w, normY(latDeg) * h};
}

void SunMapItem::ensureGeometryLoaded()
{
    if (m_geometryLoaded) {
        return;
    }
    m_geometryLoaded = true;

    QFile file(QStringLiteral(":/kadrunner/plugins/sunmap/world_countries.json"));
    if (!file.open(QIODevice::ReadOnly)) {
        return;
    }

    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    if (!doc.isArray()) {
        return;
    }

    const QJsonArray polys = doc.array();
    m_countryPaths.reserve(polys.size());

    for (const QJsonValue &polyVal : polys) {
        const QJsonArray rings = polyVal.toArray();
        QPainterPath path;
        path.setFillRule(Qt::OddEvenFill);
        for (const QJsonValue &ringVal : rings) {
            const QJsonArray pts = ringVal.toArray();
            const int count = pts.size();
            if (count < 6) {
                continue;
            }
            path.moveTo(normX(pts[0].toDouble()), normY(pts[1].toDouble()));
            for (int i = 2; i + 1 < count; i += 2) {
                path.lineTo(normX(pts[i].toDouble()), normY(pts[i + 1].toDouble()));
            }
            path.closeSubpath();
        }
        if (!path.isEmpty()) {
            m_countryPaths.append(std::move(path));
        }
    }
}

void SunMapItem::ensureBaseMap(int widthPx, int heightPx, qreal dpr)
{
    if (!m_baseMapCache.isNull() &&
        m_cachedBaseW == widthPx &&
        m_cachedBaseH == heightPx &&
        qFuzzyCompare(m_cachedBaseDpr, dpr)) {
        return;
    }

    ensureGeometryLoaded();

    const int imgW = std::max(1, static_cast<int>(std::ceil(widthPx * dpr)));
    const int imgH = std::max(1, static_cast<int>(std::ceil(heightPx * dpr)));

    QImage img(imgW, imgH, QImage::Format_ARGB32_Premultiplied);
    img.setDevicePixelRatio(dpr);
    img.fill(QColor(0xb4, 0xd2, 0xf8));

    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing, true);

    // Subtle latitude/longitude graticule
    p.setPen(QPen(QColor(255, 255, 255, 45), 0.7));
    for (int lon = -150; lon <= 150; lon += 30) {
        const double x = normX(lon) * widthPx;
        p.drawLine(QPointF(x, 0.0), QPointF(x, heightPx));
    }
    for (int lat = -60; lat <= 60; lat += 30) {
        const double y = normY(lat) * heightPx;
        p.drawLine(QPointF(0.0, y), QPointF(widthPx, y));
    }

    // Scale normalized [0,1]x[0,1] country paths to widget dimensions
    p.save();
    p.scale(widthPx, heightPx);
    QPen borderPen(QColor(0x64, 0x74, 0x8b, 140), 0.7);
    borderPen.setCosmetic(true);
    p.setPen(borderPen);
    p.setBrush(QColor(0xf8, 0xfa, 0xfc));
    for (const QPainterPath &countryPath : m_countryPaths) {
        p.drawPath(countryPath);
    }
    p.restore();
    p.end();

    m_baseMapCache = std::move(img);
    m_cachedBaseW = widthPx;
    m_cachedBaseH = heightPx;
    m_cachedBaseDpr = dpr;
}

void SunMapItem::ensureTerminator(int widthPx, int heightPx, const QDateTime &utc)
{
    const qint64 minuteBucket = utc.toSecsSinceEpoch() / 60;
    const int termW = std::max(64, widthPx / 2);
    const int termH = std::max(32, heightPx / 2);

    if (!m_terminatorCache.isNull() &&
        m_cachedTermW == termW &&
        m_cachedTermH == termH &&
        m_cachedTermMinute == minuteBucket) {
        return;
    }

    const SunCalc::GeoPoint sun = SunCalc::subsolarPoint(utc);
    const double sinDelta = std::sin(degToRad(sun.latDeg));
    const double cosDelta = std::cos(degToRad(sun.latDeg));
    const double sunLonRad = degToRad(sun.lonDeg);

    std::vector<double> cosDLon(static_cast<size_t>(termW));
    for (int x = 0; x < termW; ++x) {
        const double lon = -180.0 + (static_cast<double>(x) + 0.5) / termW * 360.0;
        cosDLon[static_cast<size_t>(x)] = std::cos(degToRad(lon) - sunLonRad);
    }

    static const QRgb kCivil = qPremultiply(qRgba(32, 46, 86, 62));
    static const QRgb kNautical = qPremultiply(qRgba(26, 39, 76, 114));
    static const QRgb kAstro = qPremultiply(qRgba(22, 34, 68, 156));
    static const QRgb kNight = qPremultiply(qRgba(18, 29, 60, 192));

    QImage mask(termW, termH, QImage::Format_ARGB32_Premultiplied);
    for (int y = 0; y < termH; ++y) {
        const double lat = kMaxLat - (static_cast<double>(y) + 0.5) / termH * kLatSpan;
        const double phi = degToRad(lat);
        const double a = std::sin(phi) * sinDelta;
        const double b = std::cos(phi) * cosDelta;

        auto *row = reinterpret_cast<QRgb *>(mask.scanLine(y));
        for (int x = 0; x < termW; ++x) {
            const double sinElev = a + b * cosDLon[static_cast<size_t>(x)];
            if (sinElev >= 0.0) {
                row[x] = 0;
            } else if (sinElev >= kSinCivil) {
                row[x] = kCivil;
            } else if (sinElev >= kSinNautical) {
                row[x] = kNautical;
            } else if (sinElev >= kSinAstro) {
                row[x] = kAstro;
            } else {
                row[x] = kNight;
            }
        }
    }

    m_terminatorCache = std::move(mask);
    m_cachedTermW = termW;
    m_cachedTermH = termH;
    m_cachedTermMinute = minuteBucket;
}

void SunMapItem::paint(QPainter *painter)
{
    const int w = static_cast<int>(std::round(width()));
    const int h = static_cast<int>(std::round(height()));
    if (w <= 0 || h <= 0) {
        return;
    }

    const qreal dpr = window() ? window()->devicePixelRatio() : 1.0;
    const QDateTime utc = (m_timestampSecs > 0)
                              ? QDateTime::fromSecsSinceEpoch(m_timestampSecs, QTimeZone::utc())
                              : QDateTime::currentDateTimeUtc();

    ensureBaseMap(w, h, dpr);
    ensureTerminator(w, h, utc);

    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setRenderHint(QPainter::SmoothPixmapTransform, true);

    painter->drawImage(QRectF(0, 0, w, h), m_baseMapCache);
    painter->drawImage(QRectF(0, 0, w, h), m_terminatorCache);

    // Moon marker
    if (m_showMoon) {
        const SunCalc::GeoPoint moon = SunCalc::sublunarPoint(utc);
        const QPointF mp = project(moon.lonDeg, moon.latDeg, w, h);
        constexpr double mr = 9.0;

        painter->setPen(QPen(QColor(0x33, 0x41, 0x55), 1.3));
        painter->setBrush(QColor(0xe2, 0xe8, 0xf0));
        painter->drawEllipse(mp, mr, mr);

        // Subtle craters
        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor(0xbd, 0xc8, 0xd8));
        painter->drawEllipse(QPointF(mp.x() - 3.0, mp.y() - 2.5), 2.5, 2.2);
        painter->drawEllipse(QPointF(mp.x() + 3.2, mp.y() + 1.5), 2.0, 1.8);
        painter->drawEllipse(QPointF(mp.x() - 0.5, mp.y() + 4.0), 1.4, 1.4);
    }

    // Sun marker
    {
        const SunCalc::GeoPoint sun = SunCalc::subsolarPoint(utc);
        const QPointF sp = project(sun.lonDeg, sun.latDeg, w, h);

        QRadialGradient glow(sp, 20.0);
        glow.setColorAt(0.0, QColor(251, 191, 36, 150));
        glow.setColorAt(0.5, QColor(249, 115, 22, 60));
        glow.setColorAt(1.0, QColor(249, 115, 22, 0));
        painter->setPen(Qt::NoPen);
        painter->setBrush(glow);
        painter->drawEllipse(sp, 20.0, 20.0);

        painter->setPen(QPen(QColor(0xf9, 0x73, 0x16), 1.6, Qt::SolidLine, Qt::RoundCap));
        for (int i = 0; i < 8; ++i) {
            const double ang = i * kPi / 4.0;
            painter->drawLine(
                QPointF(sp.x() + std::cos(ang) * 9.5, sp.y() + std::sin(ang) * 9.5),
                QPointF(sp.x() + std::cos(ang) * 13.5, sp.y() + std::sin(ang) * 13.5));
        }

        painter->setPen(QPen(QColor(0xea, 0x58, 0x0c), 1.5));
        painter->setBrush(QColor(0xfb, 0xbf, 0x24));
        painter->drawEllipse(sp, 7.5, 7.5);
    }

    // Configured location pins + mini time labels
    if (m_showPins && !m_locations.isEmpty()) {
        QFont labelFont = painter->font();
        labelFont.setPixelSize(10);
        labelFont.setWeight(QFont::Medium);
        painter->setFont(labelFont);
        const QFontMetrics fm(labelFont);

        for (const QVariant &v : m_locations) {
            const QVariantMap loc = v.toMap();
            const double lat = loc.value(QStringLiteral("lat")).toDouble();
            const double lon = loc.value(QStringLiteral("lon")).toDouble();
            const QString name = loc.value(QStringLiteral("name")).toString();
            const QString timeStr = loc.value(QStringLiteral("timeStr")).toString();
            const bool isDay = loc.value(QStringLiteral("isDay")).toBool();

            const QPointF pt = project(lon, lat, w, h);

            painter->setPen(QPen(QColor(15, 23, 42, 220), 1.4));
            painter->setBrush(isDay ? QColor(0xfb, 0xbf, 0x24) : QColor(0x60, 0xa5, 0xfa));
            painter->drawEllipse(pt, 4.0, 4.0);

            const QString caption = timeStr.isEmpty() ? name : (name + QLatin1Char(' ') + timeStr);
            const int textW = fm.horizontalAdvance(caption);
            const int boxW = textW + 10;
            const int boxH = fm.height() + 4;

            double boxX = pt.x() + 7.0;
            double boxY = pt.y() - boxH / 2.0;
            if (boxX + boxW > w - 4) {
                boxX = pt.x() - boxW - 7.0;
            }
            boxX = std::clamp(boxX, 4.0, std::max(4.0, static_cast<double>(w - boxW - 4)));
            boxY = std::clamp(boxY, 26.0, std::max(26.0, static_cast<double>(h - boxH - 4)));

            const QRectF pillRect(boxX, boxY, boxW, boxH);
            painter->setPen(QPen(QColor(255, 255, 255, 45), 0.8));
            painter->setBrush(QColor(17, 24, 39, 195));
            painter->drawRoundedRect(pillRect, 4.0, 4.0);

            painter->setPen(QColor(0xf1, 0xf5, 0xf9));
            painter->drawText(pillRect, Qt::AlignCenter, caption);
        }
    }
}
