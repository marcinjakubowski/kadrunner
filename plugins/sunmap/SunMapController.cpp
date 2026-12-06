#include "SunMapController.h"
#include "SunCalc.h"

#include <QClipboard>
#include <QDateTime>
#include <QGuiApplication>
#include <QJsonArray>
#include <QTimeZone>

#include <algorithm>
#include <cmath>

SunMapController::SunMapController(QObject *parent)
    : QObject(parent)
{
    m_timer.setInterval(15000);
    connect(&m_timer, &QTimer::timeout, this, &SunMapController::refresh);
    applyConfig(defaultConfig());
}

QJsonObject SunMapController::defaultConfig() const
{
    QJsonArray locArr;

    auto appendUniqueTz = [&](const QString &tzId, const QString &fallbackName, double fallbackLat, double fallbackLon) {
        for (const QJsonValue &v : locArr) {
            if (v.toObject().value(QStringLiteral("tz")).toString() == tzId) {
                return;
            }
        }
        const auto found = m_db.findByTz(tzId);
        QJsonObject obj;
        obj.insert(QStringLiteral("name"), found ? found->name : fallbackName);
        obj.insert(QStringLiteral("tz"), tzId);
        obj.insert(QStringLiteral("lat"), found ? found->lat : fallbackLat);
        obj.insert(QStringLiteral("lon"), found ? found->lon : fallbackLon);
        locArr.append(obj);
    };

    const QString sysTz = QString::fromUtf8(QTimeZone::systemTimeZoneId());
    if (!sysTz.isEmpty() && QTimeZone(sysTz.toUtf8()).isValid()) {
        appendUniqueTz(sysTz, sysTz.section(QLatin1Char('/'), -1).replace(QLatin1Char('_'), QLatin1Char(' ')), 0.0, 0.0);
    }
    appendUniqueTz(QStringLiteral("America/New_York"), QStringLiteral("New York"), 40.71, -74.01);
    appendUniqueTz(QStringLiteral("Asia/Tokyo"), QStringLiteral("Tokyo"), 35.65, 139.74);

    QJsonObject cfg;
    cfg.insert(QStringLiteral("showMoon"), true);
    cfg.insert(QStringLiteral("showPins"), true);
    cfg.insert(QStringLiteral("use24Hour"), true);
    cfg.insert(QStringLiteral("mapHeight"), 250);
    cfg.insert(QStringLiteral("locations"), locArr);
    return cfg;
}

void SunMapController::applyConfig(const QJsonObject &config)
{
    m_showMoon = config.value(QStringLiteral("showMoon")).toBool(true);
    m_showPins = config.value(QStringLiteral("showPins")).toBool(true);
    m_use24Hour = config.value(QStringLiteral("use24Hour")).toBool(true);
    m_mapHeight = std::clamp(config.value(QStringLiteral("mapHeight")).toInt(250), 160, 460);

    m_configured.clear();
    const QJsonArray arr = config.value(QStringLiteral("locations")).toArray();
    for (const QJsonValue &v : arr) {
        const QJsonObject o = v.toObject();
        const QString tzId = o.value(QStringLiteral("tz")).toString();
        if (tzId.isEmpty() || !QTimeZone(tzId.toUtf8()).isValid()) {
            continue;
        }
        ConfiguredLocation loc;
        loc.name = o.value(QStringLiteral("name")).toString();
        loc.tzId = tzId;
        loc.lat = o.value(QStringLiteral("lat")).toDouble();
        loc.lon = o.value(QStringLiteral("lon")).toDouble();
        if (loc.name.isEmpty()) {
            const auto found = m_db.findByTz(tzId);
            loc.name = found ? found->name : tzId;
        }
        m_configured.append(loc);
    }

    rebuildLiveLocations();
    emit settingsChanged();
}

QJsonObject SunMapController::toJsonConfig() const
{
    QJsonArray arr;
    for (const auto &loc : m_configured) {
        QJsonObject o;
        o.insert(QStringLiteral("name"), loc.name);
        o.insert(QStringLiteral("tz"), loc.tzId);
        o.insert(QStringLiteral("lat"), loc.lat);
        o.insert(QStringLiteral("lon"), loc.lon);
        arr.append(o);
    }
    QJsonObject cfg;
    cfg.insert(QStringLiteral("showMoon"), m_showMoon);
    cfg.insert(QStringLiteral("showPins"), m_showPins);
    cfg.insert(QStringLiteral("use24Hour"), m_use24Hour);
    cfg.insert(QStringLiteral("mapHeight"), m_mapHeight);
    cfg.insert(QStringLiteral("locations"), arr);
    return cfg;
}

void SunMapController::setShowMoon(bool show)
{
    if (m_showMoon == show) {
        return;
    }
    m_showMoon = show;
    emit settingsChanged();
    emit dataUpdated();
    emit configUpdated(toJsonConfig());
}

void SunMapController::setShowPins(bool show)
{
    if (m_showPins == show) {
        return;
    }
    m_showPins = show;
    emit settingsChanged();
    emit dataUpdated();
    emit configUpdated(toJsonConfig());
}

void SunMapController::setUse24Hour(bool use24)
{
    if (m_use24Hour == use24) {
        return;
    }
    m_use24Hour = use24;
    rebuildLiveLocations();
    emit settingsChanged();
    emit configUpdated(toJsonConfig());
}

void SunMapController::setMapHeight(int height)
{
    const int clamped = std::clamp(height, 160, 460);
    if (m_mapHeight == clamped) {
        return;
    }
    m_mapHeight = clamped;
    emit settingsChanged();
    emit configUpdated(toJsonConfig());
}

void SunMapController::setLauncherVisible(bool visible)
{
    if (visible) {
        refresh();
        if (!m_timer.isActive()) {
            m_timer.start();
        }
    } else {
        m_timer.stop();
    }
}

void SunMapController::refresh()
{
    rebuildLiveLocations();
}

QVariantList SunMapController::searchLocations(const QString &query) const
{
    const QList<LocationInfo> hits = m_db.search(query, 25);
    QVariantList out;
    out.reserve(hits.size());
    for (const auto &loc : hits) {
        QVariantMap map;
        map.insert(QStringLiteral("name"), loc.name);
        map.insert(QStringLiteral("tz"), loc.tzId);
        map.insert(QStringLiteral("countryCodes"), loc.countryCodes);
        map.insert(QStringLiteral("lat"), loc.lat);
        map.insert(QStringLiteral("lon"), loc.lon);
        out.append(map);
    }
    return out;
}

void SunMapController::addLocation(const QString &name, const QString &tzId, double lat, double lon)
{
    if (tzId.isEmpty() || !QTimeZone(tzId.toUtf8()).isValid()) {
        return;
    }
    for (const auto &existing : m_configured) {
        if (existing.tzId == tzId && existing.name == name) {
            return;
        }
    }
    m_configured.append({name, tzId, lat, lon});
    rebuildLiveLocations();
    emit configUpdated(toJsonConfig());
}

void SunMapController::removeLocation(int index)
{
    if (index < 0 || index >= m_configured.size()) {
        return;
    }
    m_configured.removeAt(index);
    rebuildLiveLocations();
    emit configUpdated(toJsonConfig());
}

void SunMapController::moveLocation(int fromIndex, int toIndex)
{
    if (fromIndex < 0 || fromIndex >= m_configured.size() ||
        toIndex < 0 || toIndex >= m_configured.size() ||
        fromIndex == toIndex) {
        return;
    }
    m_configured.move(fromIndex, toIndex);
    rebuildLiveLocations();
    emit configUpdated(toJsonConfig());
}

bool SunMapController::copyLocationTime(int index)
{
    if (index < 0 || index >= m_liveLocations.size()) {
        return false;
    }
    const QVariantMap loc = m_liveLocations.at(index).toMap();
    const QString text = QStringLiteral("%1: %2 %3 (%4)")
                             .arg(loc.value(QStringLiteral("name")).toString(),
                                  loc.value(QStringLiteral("timeStr")).toString(),
                                  loc.value(QStringLiteral("tzAbbr")).toString(),
                                  loc.value(QStringLiteral("utcOffset")).toString());
    if (QClipboard *cb = QGuiApplication::clipboard()) {
        cb->setText(text);
        return true;
    }
    return false;
}

bool SunMapController::copyLocationTimeByTz(const QString &tzId)
{
    for (int i = 0; i < m_liveLocations.size(); ++i) {
        const QVariantMap loc = m_liveLocations.at(i).toMap();
        if (loc.value(QStringLiteral("tz")).toString() == tzId) {
            return copyLocationTime(i);
        }
    }
    return false;
}

QString SunMapController::formatOffset(int offsetSecs) const
{
    if (offsetSecs == 0) {
        return QStringLiteral("UTC");
    }
    const QChar sign = (offsetSecs >= 0) ? QLatin1Char('+') : QLatin1Char('-');
    const int absSecs = std::abs(offsetSecs);
    const int hours = absSecs / 3600;
    const int mins = (absSecs % 3600) / 60;
    if (mins == 0) {
        return QStringLiteral("UTC%1%2").arg(sign).arg(hours);
    }
    return QStringLiteral("UTC%1%2:%3").arg(sign).arg(hours).arg(mins, 2, 10, QLatin1Char('0'));
}

void SunMapController::rebuildLiveLocations()
{
    const QDateTime utcNow = QDateTime::currentDateTimeUtc();
    const QDate localDate = QDateTime::currentDateTime().date();
    const SunCalc::GeoPoint sun = SunCalc::subsolarPoint(utcNow);

    m_timestampSecs = utcNow.toSecsSinceEpoch();
    m_utcTimeText = utcNow.toString(QStringLiteral("yyyy-MM-dd HH:mm 'UTC'"));

    const QString timeFmt = m_use24Hour ? QStringLiteral("HH:mm") : QStringLiteral("h:mm AP");

    QVariantList list;
    list.reserve(m_configured.size());
    for (const auto &loc : m_configured) {
        const QTimeZone tz(loc.tzId.toUtf8());
        const QDateTime zoned = utcNow.toTimeZone(tz);
        const int offsetSecs = tz.offsetFromUtc(utcNow);
        const qint64 daysDiff = localDate.daysTo(zoned.date());
        const QString dayDelta = (daysDiff > 0)
                                     ? QStringLiteral("+%1d").arg(daysDiff)
                                     : ((daysDiff < 0) ? QStringLiteral("%1d").arg(daysDiff) : QString());
        const double elev = SunCalc::solarElevationDeg(loc.lat, loc.lon, sun);

        QVariantMap map;
        map.insert(QStringLiteral("name"), loc.name);
        map.insert(QStringLiteral("tz"), loc.tzId);
        map.insert(QStringLiteral("lat"), loc.lat);
        map.insert(QStringLiteral("lon"), loc.lon);
        map.insert(QStringLiteral("timeStr"), zoned.toString(timeFmt));
        map.insert(QStringLiteral("dateStr"), zoned.toString(QStringLiteral("ddd, MMM d")));
        map.insert(QStringLiteral("tzAbbr"), tz.abbreviation(utcNow));
        map.insert(QStringLiteral("utcOffset"), formatOffset(offsetSecs));
        map.insert(QStringLiteral("dayDelta"), dayDelta);
        map.insert(QStringLiteral("isDay"), elev >= 0.0);
        map.insert(QStringLiteral("sunElevDeg"), std::round(elev * 10.0) / 10.0);
        list.append(map);
    }

    m_liveLocations = std::move(list);
    emit dataUpdated();
}
