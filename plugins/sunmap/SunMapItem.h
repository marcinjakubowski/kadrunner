#pragma once

#include <QImage>
#include <QPainterPath>
#include <QQuickPaintedItem>
#include <QVariantList>
#include <QVector>

/**
 * Renders an equirectangular world map with live day/night terminator,
 * 3 twilight bands, subsolar sun icon, sublunar moon icon, and location pins.
 */
class SunMapItem : public QQuickPaintedItem
{
    Q_OBJECT
    Q_PROPERTY(QVariantList locations READ locations WRITE setLocations NOTIFY locationsChanged)
    Q_PROPERTY(bool showMoon READ showMoon WRITE setShowMoon NOTIFY showMoonChanged)
    Q_PROPERTY(bool showPins READ showPins WRITE setShowPins NOTIFY showPinsChanged)
    Q_PROPERTY(qint64 timestampSecs READ timestampSecs WRITE setTimestampSecs NOTIFY timestampSecsChanged)

public:
    explicit SunMapItem(QQuickItem *parent = nullptr);

    QVariantList locations() const { return m_locations; }
    void setLocations(const QVariantList &locations);

    bool showMoon() const { return m_showMoon; }
    void setShowMoon(bool show);

    bool showPins() const { return m_showPins; }
    void setShowPins(bool show);

    qint64 timestampSecs() const { return m_timestampSecs; }
    void setTimestampSecs(qint64 secs);

    void paint(QPainter *painter) override;

Q_SIGNALS:
    void locationsChanged();
    void showMoonChanged();
    void showPinsChanged();
    void timestampSecsChanged();

private:
    void ensureGeometryLoaded();
    void ensureBaseMap(int widthPx, int heightPx, qreal dpr);
    void ensureTerminator(int widthPx, int heightPx, const QDateTime &utc);
    QPointF project(double lonDeg, double latDeg, double w, double h) const;

    QVariantList m_locations;
    bool m_showMoon = true;
    bool m_showPins = true;
    qint64 m_timestampSecs = 0;

    bool m_geometryLoaded = false;
    QVector<QPainterPath> m_countryPaths;

    QImage m_baseMapCache;
    int m_cachedBaseW = 0;
    int m_cachedBaseH = 0;
    qreal m_cachedBaseDpr = 0.0;

    QImage m_terminatorCache;
    int m_cachedTermW = 0;
    int m_cachedTermH = 0;
    qint64 m_cachedTermMinute = -1;
};
