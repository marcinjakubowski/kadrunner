#include "LocationDatabase.h"

#include <QFile>
#include <QTextStream>
#include <QTimeZone>

namespace {
bool parseIso6709(const QString &coord, double &latOut, double &lonOut)
{
    if (coord.size() < 11) {
        return false;
    }

    int splitIdx = -1;
    for (int i = 1; i < coord.size(); ++i) {
        if (coord[i] == QLatin1Char('+') || coord[i] == QLatin1Char('-')) {
            splitIdx = i;
            break;
        }
    }
    if (splitIdx < 5) {
        return false;
    }

    auto parsePart = [](const QString &part, int degDigits, double &out) -> bool {
        if (part.size() != 1 + degDigits + 2 && part.size() != 1 + degDigits + 4) {
            return false;
        }
        const double sign = (part[0] == QLatin1Char('-')) ? -1.0 : 1.0;
        bool okDeg = false;
        bool okMin = false;
        bool okSec = true;
        const int deg = part.mid(1, degDigits).toInt(&okDeg);
        const int min = part.mid(1 + degDigits, 2).toInt(&okMin);
        const int sec = (part.size() == 1 + degDigits + 4)
                            ? part.mid(1 + degDigits + 2, 2).toInt(&okSec)
                            : 0;
        if (!okDeg || !okMin || !okSec) {
            return false;
        }
        out = sign * (static_cast<double>(deg) + static_cast<double>(min) / 60.0 + static_cast<double>(sec) / 3600.0);
        return true;
    };

    const QString latStr = coord.left(splitIdx);
    const QString lonStr = coord.mid(splitIdx);
    return parsePart(latStr, 2, latOut) && parsePart(lonStr, 3, lonOut);
}

QString cityNameFromTz(const QString &tzId)
{
    const int slash = tzId.lastIndexOf(QLatin1Char('/'));
    QString raw = (slash >= 0) ? tzId.mid(slash + 1) : tzId;
    raw.replace(QLatin1Char('_'), QLatin1Char(' '));
    return raw;
}
} // namespace

LocationDatabase::LocationDatabase()
{
    loadZoneTab();
    addCuratedAliases();
}

void LocationDatabase::loadZoneTab()
{
    QFile file(QStringLiteral("/usr/share/zoneinfo/zone1970.tab"));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return;
    }

    QTextStream in(&file);
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char('#'))) {
            continue;
        }
        const QStringList cols = line.split(QLatin1Char('\t'));
        if (cols.size() < 3) {
            continue;
        }
        const QString &countries = cols[0];
        const QString &coordStr = cols[1];
        const QString &tzId = cols[2];

        double lat = 0.0;
        double lon = 0.0;
        if (!parseIso6709(coordStr, lat, lon)) {
            continue;
        }
        if (!QTimeZone(tzId.toUtf8()).isValid()) {
            continue;
        }

        m_locations.append({cityNameFromTz(tzId), tzId, countries, lat, lon});
    }
}

void LocationDatabase::addCuratedAliases()
{
    struct Alias {
        const char *name;
        const char *tz;
        const char *cc;
        double lat;
        double lon;
    };

    static const Alias kAliases[] = {
        {"UTC", "Etc/UTC", "UTC", 0.0, 0.0},
        {"San Francisco", "America/Los_Angeles", "US", 37.77, -122.42},
        {"Seattle", "America/Los_Angeles", "US", 47.61, -122.33},
        {"San Diego", "America/Los_Angeles", "US", 32.72, -117.16},
        {"Boston", "America/New_York", "US", 42.36, -71.06},
        {"Miami", "America/New_York", "US", 25.76, -80.19},
        {"Washington DC", "America/New_York", "US", 38.91, -77.04},
        {"Atlanta", "America/New_York", "US", 33.75, -84.39},
        {"Austin", "America/Chicago", "US", 30.27, -97.74},
        {"Dallas", "America/Chicago", "US", 32.78, -96.80},
        {"Ottawa", "America/Toronto", "CA", 45.42, -75.70},
        {"Rio de Janeiro", "America/Sao_Paulo", "BR", -22.91, -43.17},
        {"Edinburgh", "Europe/London", "GB", 55.95, -3.19},
        {"Munich", "Europe/Berlin", "DE", 48.14, 11.58},
        {"Frankfurt", "Europe/Berlin", "DE", 50.11, 8.68},
        {"Krakow", "Europe/Warsaw", "PL", 50.06, 19.94},
        {"Wroclaw", "Europe/Warsaw", "PL", 51.11, 17.04},
        {"Gdansk", "Europe/Warsaw", "PL", 54.35, 18.65},
        {"Barcelona", "Europe/Madrid", "ES", 41.39, 2.17},
        {"Milan", "Europe/Rome", "IT", 45.46, 9.19},
        {"Mumbai", "Asia/Kolkata", "IN", 19.08, 72.88},
        {"Beijing", "Asia/Shanghai", "CN", 39.90, 116.41},
        {"Melbourne", "Australia/Melbourne", "AU", -37.81, 144.96},
    };

    for (const auto &a : kAliases) {
        const QString tzId = QString::fromLatin1(a.tz);
        if (QTimeZone(tzId.toUtf8()).isValid()) {
            m_locations.append({
                QString::fromUtf8(a.name),
                tzId,
                QString::fromLatin1(a.cc),
                a.lat,
                a.lon,
            });
        }
    }
}

QList<LocationInfo> LocationDatabase::search(const QString &query, int limit) const
{
    const QString trimmed = query.trimmed();
    QList<LocationInfo> prefixMatches;
    QList<LocationInfo> substringMatches;

    for (const auto &loc : m_locations) {
        if (trimmed.isEmpty()) {
            prefixMatches.append(loc);
            if (prefixMatches.size() >= limit) {
                break;
            }
            continue;
        }
        if (loc.name.startsWith(trimmed, Qt::CaseInsensitive)) {
            prefixMatches.append(loc);
        } else if (loc.name.contains(trimmed, Qt::CaseInsensitive) ||
                   loc.tzId.contains(trimmed, Qt::CaseInsensitive) ||
                   loc.countryCodes.contains(trimmed, Qt::CaseInsensitive)) {
            substringMatches.append(loc);
        }
    }

    QList<LocationInfo> combined = prefixMatches;
    for (const auto &m : substringMatches) {
        if (combined.size() >= limit) {
            break;
        }
        combined.append(m);
    }
    if (combined.size() > limit) {
        combined.resize(limit);
    }
    return combined;
}

std::optional<LocationInfo> LocationDatabase::findByTz(const QString &tzId) const
{
    for (const auto &loc : m_locations) {
        if (loc.tzId == tzId) {
            return loc;
        }
    }
    return std::nullopt;
}
