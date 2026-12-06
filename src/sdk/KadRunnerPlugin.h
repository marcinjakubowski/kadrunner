#pragma once

#include <QFlags>
#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QUrl>
#include <QVariantList>

class QQmlEngine;

#define KadRunnerPlugin_iid "org.kadath.KadRunner.Plugin/1.0"

class KadRunnerPlugin
{
public:
    enum Capability {
        ProvidesResults = 0x1,
        ProvidesView = 0x2,
        ProvidesConfig = 0x4,
    };
    Q_DECLARE_FLAGS(Capabilities, Capability)

    virtual ~KadRunnerPlugin() = default;

    // Metadata
    virtual QString id() const = 0;
    virtual QString name() const = 0;
    virtual QString description() const = 0;
    virtual QString iconName() const { return QStringLiteral("application-x-addon"); }
    virtual QString defaultKeyword() const { return {}; }
    virtual Capabilities capabilities() const = 0;

    // Lifecycle
    virtual void initialize(QQmlEngine *engine) = 0;
    virtual void onLauncherShown() {}
    virtual void onLauncherHidden() {}
    virtual void onQueryChanged(const QString &query) { Q_UNUSED(query); }

    // QML views & C++-owned controller
    virtual QUrl viewQmlUrl() const { return {}; }
    virtual QUrl configQmlUrl() const { return {}; }
    virtual QObject *controller() { return nullptr; }

    // Configuration
    virtual QJsonObject defaultConfig() const { return {}; }
    virtual void applyConfig(const QJsonObject &config) { Q_UNUSED(config); }
    virtual QJsonObject currentConfig() const { return {}; }

    // Optional search result items (QVariantMap: id, display, subtext, category, decoration)
    virtual QVariantList queryResults(const QString &query) const
    {
        Q_UNUSED(query);
        return {};
    }
    virtual bool activateResult(const QString &resultId)
    {
        Q_UNUSED(resultId);
        return false;
    }
};

Q_DECLARE_OPERATORS_FOR_FLAGS(KadRunnerPlugin::Capabilities)
Q_DECLARE_INTERFACE(KadRunnerPlugin, KadRunnerPlugin_iid)
