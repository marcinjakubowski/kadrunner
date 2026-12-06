#include "SunMapPlugin.h"
#include "SunMapItem.h"

#include <QQmlEngine>

static void initSunMapResources()
{
    Q_INIT_RESOURCE(sunmap);
}

SunMapPlugin::SunMapPlugin(QObject *parent)
    : QObject(parent)
    , m_controller(new SunMapController(this))
{
}

void SunMapPlugin::initialize(QQmlEngine *engine)
{
    Q_UNUSED(engine);
    initSunMapResources();
    qmlRegisterType<SunMapItem>("KadRunner.SunMap", 1, 0, "SunMapItem");
}

void SunMapPlugin::onLauncherShown()
{
    m_controller->setLauncherVisible(true);
}

void SunMapPlugin::onLauncherHidden()
{
    m_controller->setLauncherVisible(false);
}

QJsonObject SunMapPlugin::defaultConfig() const
{
    return m_controller->defaultConfig();
}

void SunMapPlugin::applyConfig(const QJsonObject &config)
{
    m_controller->applyConfig(config);
}

QJsonObject SunMapPlugin::currentConfig() const
{
    return m_controller->toJsonConfig();
}

QVariantList SunMapPlugin::queryResults(const QString &query) const
{
    const QString trimmed = query.trimmed();
    if (trimmed.size() < 2) {
        return {};
    }

    QVariantList results;
    const QVariantList locs = m_controller->locations();
    for (int i = 0; i < locs.size(); ++i) {
        const QVariantMap loc = locs.at(i).toMap();
        const QString name = loc.value(QStringLiteral("name")).toString();
        const QString tz = loc.value(QStringLiteral("tz")).toString();
        if (!name.contains(trimmed, Qt::CaseInsensitive) &&
            !tz.contains(trimmed, Qt::CaseInsensitive)) {
            continue;
        }

        const QString timeStr = loc.value(QStringLiteral("timeStr")).toString();
        const QString tzAbbr = loc.value(QStringLiteral("tzAbbr")).toString();
        const QString utcOffset = loc.value(QStringLiteral("utcOffset")).toString();
        const QString dayDelta = loc.value(QStringLiteral("dayDelta")).toString();
        const bool isDay = loc.value(QStringLiteral("isDay")).toBool();

        QString display = QStringLiteral("%1 — %2 %3 (%4)").arg(name, timeStr, tzAbbr, utcOffset);
        if (!dayDelta.isEmpty()) {
            display += QStringLiteral(" [%1]").arg(dayDelta);
        }

        QVariantMap row;
        row.insert(QStringLiteral("id"), QStringLiteral("%1:%2").arg(i).arg(tz));
        row.insert(QStringLiteral("display"), display);
        row.insert(QStringLiteral("subtext"), QStringLiteral("%1 · Click or Enter to copy time").arg(isDay ? QStringLiteral("Daylight") : QStringLiteral("Night")));
        row.insert(QStringLiteral("category"), QStringLiteral("World Clock"));
        row.insert(QStringLiteral("decoration"), QStringLiteral("preferences-system-time"));
        results.append(row);
    }
    return results;
}

bool SunMapPlugin::activateResult(const QString &resultId)
{
    const int colon = resultId.indexOf(QLatin1Char(':'));
    if (colon <= 0) {
        return false;
    }
    bool ok = false;
    const int idx = resultId.left(colon).toInt(&ok);
    if (ok) {
        return m_controller->copyLocationTime(idx);
    }
    return m_controller->copyLocationTimeByTz(resultId.mid(colon + 1));
}
