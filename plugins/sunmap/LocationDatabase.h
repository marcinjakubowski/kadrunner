#pragma once

#include <QList>
#include <QString>
#include <optional>

struct LocationInfo {
    QString name;
    QString tzId;
    QString countryCodes;
    double lat = 0.0;
    double lon = 0.0;
};

/**
 * Loads IANA timezone locations + coordinates from /usr/share/zoneinfo/zone1970.tab
 * supplemented with popular city aliases.
 */
class LocationDatabase
{
public:
    LocationDatabase();

    QList<LocationInfo> search(const QString &query, int limit = 25) const;
    std::optional<LocationInfo> findByTz(const QString &tzId) const;
    const QList<LocationInfo> &all() const { return m_locations; }

private:
    void loadZoneTab();
    void addCuratedAliases();

    QList<LocationInfo> m_locations;
};
