#pragma once

#include "KadRunnerPlugin.h"
#include "SunMapController.h"

#include <QObject>

class SunMapPlugin : public QObject, public KadRunnerPlugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID KadRunnerPlugin_iid)
    Q_INTERFACES(KadRunnerPlugin)

public:
    explicit SunMapPlugin(QObject *parent = nullptr);

    QString id() const override { return QStringLiteral("sunmap"); }
    QString name() const override { return QStringLiteral("Sun Map & World Clocks"); }
    QString description() const override
    {
        return QStringLiteral("Day/night world map with twilight zones, sun/moon position, and live timezone clocks.");
    }
    QString iconName() const override { return QStringLiteral("preferences-system-time"); }
    QString defaultKeyword() const override { return QStringLiteral("sun"); }
    Capabilities capabilities() const override
    {
        return ProvidesResults | ProvidesView | ProvidesConfig;
    }

    void initialize(QQmlEngine *engine) override;
    void onLauncherShown() override;
    void onLauncherHidden() override;

    QUrl viewQmlUrl() const override
    {
        return QUrl(QStringLiteral("qrc:/kadrunner/plugins/sunmap/SunMapView.qml"));
    }
    QUrl configQmlUrl() const override
    {
        return QUrl(QStringLiteral("qrc:/kadrunner/plugins/sunmap/SunMapConfig.qml"));
    }
    QObject *controller() override { return m_controller; }

    QJsonObject defaultConfig() const override;
    void applyConfig(const QJsonObject &config) override;
    QJsonObject currentConfig() const override;

    QVariantList queryResults(const QString &query) const override;
    bool activateResult(const QString &resultId) override;

private:
    SunMapController *m_controller = nullptr;
};
