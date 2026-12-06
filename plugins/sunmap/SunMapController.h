#pragma once

#include "LocationDatabase.h"

#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QString>
#include <QTimer>
#include <QVariantList>

struct ConfiguredLocation {
    QString name;
    QString tzId;
    double lat = 0.0;
    double lon = 0.0;
};

/**
 * Manages Sun Map configuration, live world clock formatting, timezone search,
 * and refresh timing when the launcher is visible.
 */
class SunMapController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString utcTimeText READ utcTimeText NOTIFY dataUpdated)
    Q_PROPERTY(qint64 timestampSecs READ timestampSecs NOTIFY dataUpdated)
    Q_PROPERTY(QVariantList locations READ locations NOTIFY dataUpdated)
    Q_PROPERTY(bool showMoon READ showMoon WRITE setShowMoon NOTIFY settingsChanged)
    Q_PROPERTY(bool showPins READ showPins WRITE setShowPins NOTIFY settingsChanged)
    Q_PROPERTY(bool use24Hour READ use24Hour WRITE setUse24Hour NOTIFY settingsChanged)
    Q_PROPERTY(int mapHeight READ mapHeight WRITE setMapHeight NOTIFY settingsChanged)

public:
    explicit SunMapController(QObject *parent = nullptr);

    QString utcTimeText() const { return m_utcTimeText; }
    qint64 timestampSecs() const { return m_timestampSecs; }
    QVariantList locations() const { return m_liveLocations; }

    bool showMoon() const { return m_showMoon; }
    void setShowMoon(bool show);

    bool showPins() const { return m_showPins; }
    void setShowPins(bool show);

    bool use24Hour() const { return m_use24Hour; }
    void setUse24Hour(bool use24);

    int mapHeight() const { return m_mapHeight; }
    void setMapHeight(int height);

    QJsonObject defaultConfig() const;
    void applyConfig(const QJsonObject &config);
    QJsonObject toJsonConfig() const;

    void setLauncherVisible(bool visible);
    void refresh();

    Q_INVOKABLE QVariantList searchLocations(const QString &query) const;
    Q_INVOKABLE void addLocation(const QString &name, const QString &tzId, double lat, double lon);
    Q_INVOKABLE void removeLocation(int index);
    Q_INVOKABLE void moveLocation(int fromIndex, int toIndex);
    Q_INVOKABLE bool copyLocationTime(int index);
    Q_INVOKABLE bool copyLocationTimeByTz(const QString &tzId);

Q_SIGNALS:
    void dataUpdated();
    void settingsChanged();
    void configUpdated(const QJsonObject &config);

private:
    void rebuildLiveLocations();
    QString formatOffset(int offsetSecs) const;

    LocationDatabase m_db;
    QList<ConfiguredLocation> m_configured;
    QVariantList m_liveLocations;
    QString m_utcTimeText;
    qint64 m_timestampSecs = 0;

    bool m_showMoon = true;
    bool m_showPins = true;
    bool m_use24Hour = true;
    int m_mapHeight = 250;

    QTimer m_timer;
};
