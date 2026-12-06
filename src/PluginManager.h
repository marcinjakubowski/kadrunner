#pragma once

#include "sdk/KadRunnerPlugin.h"

#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

class QPluginLoader;
class QQmlEngine;

/**
 * Discovers, loads, configures, and coordinates runtime KadRunner plugins.
 */
class PluginManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList plugins READ plugins NOTIFY pluginsChanged)
    Q_PROPERTY(QVariantMap activeReplacePlugin READ activeReplacePlugin NOTIFY activePluginsChanged)
    Q_PROPERTY(QVariantList pinnedBelowPlugins READ pinnedBelowPlugins NOTIFY activePluginsChanged)

public:
    explicit PluginManager(QQmlEngine *engine, QObject *parent = nullptr);
    ~PluginManager() override;

    void loadPlugins();

    QVariantList plugins() const;
    QVariantMap activeReplacePlugin() const;
    QVariantList pinnedBelowPlugins() const;

    bool hasActiveReplacePlugin() const { return !m_activeReplacePluginId.isEmpty(); }
    void updateQuery(const QString &query);
    QVariantList queryPluginResults(const QString &query) const;
    bool activatePluginResult(const QString &pluginId, const QString &resultId);
    void notifyLauncherShown();
    void notifyLauncherHidden();

    Q_INVOKABLE void setPluginEnabled(const QString &id, bool enabled);
    Q_INVOKABLE void setPluginDisplayMode(const QString &id, const QString &mode);
    Q_INVOKABLE void setPluginKeyword(const QString &id, const QString &keyword);
    Q_INVOKABLE void updatePluginConfig(const QString &id, const QVariantMap &config);

Q_SIGNALS:
    void pluginsChanged();
    void activePluginsChanged();

private Q_SLOTS:
    void onControllerConfigUpdated(const QJsonObject &config);

private:
    struct LoadedPlugin {
        QPluginLoader *loader = nullptr;
        KadRunnerPlugin *plugin = nullptr;
        bool enabled = true;
        QString displayMode;
        QString keyword;
        QJsonObject config;
    };

    LoadedPlugin *findPlugin(const QString &id);
    const LoadedPlugin *findPlugin(const QString &id) const;
    QVariantMap toVariantMap(const LoadedPlugin &entry) const;
    QJsonObject mergeConfig(const QJsonObject &defaults, const QJsonObject &saved) const;
    void loadSettingsFile();
    void saveSettingsFile() const;

    QQmlEngine *m_engine = nullptr;
    QString m_cfgPath;
    QJsonObject m_savedRoot;
    QList<LoadedPlugin> m_plugins;
    QString m_activeReplacePluginId;
    QString m_lastQuery;
};
