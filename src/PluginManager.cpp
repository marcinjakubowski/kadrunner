#include "PluginManager.h"

#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJSEngine>
#include <QJsonDocument>
#include <QMetaObject>
#include <QPluginLoader>
#include <QQmlEngine>
#include <QSet>
#include <QStandardPaths>

PluginManager::PluginManager(QQmlEngine *engine, QObject *parent)
    : QObject(parent)
    , m_engine(engine)
{
    const QString cfgDir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    QDir().mkpath(cfgDir);
    m_cfgPath = cfgDir + QStringLiteral("/plugins.json");
    loadSettingsFile();
}

PluginManager::~PluginManager() = default;

void PluginManager::loadPlugins()
{
    QStringList candidateDirs;
    const QString envDir = qEnvironmentVariable("KADRUNNER_PLUGIN_DIR");
    if (!envDir.isEmpty()) {
        candidateDirs << envDir;
    }
    const QString appDir = QCoreApplication::applicationDirPath();
    candidateDirs << appDir + QStringLiteral("/plugins")
                  << appDir + QStringLiteral("/../lib/kadrunner/plugins")
                  << QDir::homePath() + QStringLiteral("/.local/lib/kadrunner/plugins")
                  << QStringLiteral("/usr/lib/kadrunner/plugins");

    QSet<QString> visitedDirs;
    QSet<QString> loadedIds;

    for (const QString &rawDir : candidateDirs) {
        const QFileInfo dirInfo(rawDir);
        if (!dirInfo.exists() || !dirInfo.isDir()) {
            continue;
        }
        const QString canonicalDir = dirInfo.canonicalFilePath();
        if (visitedDirs.contains(canonicalDir)) {
            continue;
        }
        visitedDirs.insert(canonicalDir);

        const QDir dir(canonicalDir);
        const QStringList files = dir.entryList({QStringLiteral("*.so")}, QDir::Files);
        for (const QString &fileName : files) {
            const QString fullPath = dir.absoluteFilePath(fileName);
            auto *loader = new QPluginLoader(fullPath, this);
            QObject *instance = loader->instance();
            if (!instance) {
                qWarning() << "Failed to load plugin" << fullPath << loader->errorString();
                loader->deleteLater();
                continue;
            }
            auto *plugin = qobject_cast<KadRunnerPlugin *>(instance);
            if (!plugin) {
                qWarning() << "Plugin does not implement KadRunnerPlugin:" << fullPath;
                loader->unload();
                loader->deleteLater();
                continue;
            }
            const QString id = plugin->id();
            if (id.isEmpty() || loadedIds.contains(id)) {
                loader->deleteLater();
                continue;
            }
            loadedIds.insert(id);

            plugin->initialize(m_engine);
            if (QObject *ctrl = plugin->controller()) {
                QJSEngine::setObjectOwnership(ctrl, QJSEngine::CppOwnership);
                if (ctrl->metaObject()->indexOfSignal("configUpdated(QJsonObject)") >= 0) {
                    connect(ctrl, SIGNAL(configUpdated(QJsonObject)),
                            this, SLOT(onControllerConfigUpdated(QJsonObject)));
                }
            }

            const QJsonObject savedPlugin = m_savedRoot.value(id).toObject();
            const bool hasView = plugin->capabilities().testFlag(KadRunnerPlugin::ProvidesView);
            const QString defaultMode = hasView ? QStringLiteral("on_keyword") : QStringLiteral("results_only");

            LoadedPlugin entry;
            entry.loader = loader;
            entry.plugin = plugin;
            entry.enabled = savedPlugin.value(QStringLiteral("enabled")).toBool(true);
            const QString savedMode = savedPlugin.value(QStringLiteral("displayMode")).toString(defaultMode);
            if (savedMode == QLatin1String("on_keyword") ||
                savedMode == QLatin1String("pinned_below") ||
                savedMode == QLatin1String("results_only")) {
                entry.displayMode = (hasView || savedMode == QLatin1String("results_only")) ? savedMode : defaultMode;
            } else {
                entry.displayMode = defaultMode;
            }
            entry.keyword = savedPlugin.contains(QStringLiteral("keyword"))
                                ? savedPlugin.value(QStringLiteral("keyword")).toString()
                                : plugin->defaultKeyword();
            entry.config = mergeConfig(plugin->defaultConfig(),
                                       savedPlugin.value(QStringLiteral("config")).toObject());

            plugin->applyConfig(entry.config);
            m_plugins.append(entry);
            qInfo() << "Loaded KadRunner plugin:" << id << "(" << plugin->name() << ")";
        }
    }

    emit pluginsChanged();
    emit activePluginsChanged();
}

QVariantList PluginManager::plugins() const
{
    QVariantList list;
    list.reserve(m_plugins.size());
    for (const auto &entry : m_plugins) {
        list.append(toVariantMap(entry));
    }
    return list;
}

QVariantMap PluginManager::activeReplacePlugin() const
{
    if (m_activeReplacePluginId.isEmpty()) {
        return {};
    }
    const LoadedPlugin *entry = findPlugin(m_activeReplacePluginId);
    if (!entry || !entry->enabled) {
        return {};
    }
    return toVariantMap(*entry);
}

QVariantList PluginManager::pinnedBelowPlugins() const
{
    QVariantList list;
    for (const auto &entry : m_plugins) {
        if (!entry.enabled) {
            continue;
        }
        if (!entry.plugin->capabilities().testFlag(KadRunnerPlugin::ProvidesView)) {
            continue;
        }
        if (entry.displayMode != QLatin1String("pinned_below")) {
            continue;
        }
        if (entry.plugin->id() == m_activeReplacePluginId) {
            continue;
        }
        list.append(toVariantMap(entry));
    }
    return list;
}

void PluginManager::updateQuery(const QString &query)
{
    m_lastQuery = query;
    const QString trimmed = query.trimmed();

    QString matchedId;
    if (!trimmed.isEmpty()) {
        for (const auto &entry : m_plugins) {
            if (!entry.enabled) {
                continue;
            }
            if (!entry.plugin->capabilities().testFlag(KadRunnerPlugin::ProvidesView)) {
                continue;
            }
            if (entry.displayMode != QLatin1String("on_keyword")) {
                continue;
            }
            const QString kw = entry.keyword.trimmed();
            if (kw.isEmpty()) {
                continue;
            }
            if (trimmed.compare(kw, Qt::CaseInsensitive) == 0 ||
                trimmed.startsWith(kw + QLatin1Char(' '), Qt::CaseInsensitive)) {
                matchedId = entry.plugin->id();
                break;
            }
        }
    }

    const bool changed = (m_activeReplacePluginId != matchedId);
    m_activeReplacePluginId = matchedId;

    for (const auto &entry : m_plugins) {
        if (entry.enabled) {
            entry.plugin->onQueryChanged(query);
        }
    }

    if (changed) {
        emit activePluginsChanged();
    }
}

QVariantList PluginManager::queryPluginResults(const QString &query) const
{
    if (!m_activeReplacePluginId.isEmpty() || query.trimmed().isEmpty()) {
        return {};
    }

    QVariantList results;
    for (const auto &entry : m_plugins) {
        if (!entry.enabled) {
            continue;
        }
        if (!entry.plugin->capabilities().testFlag(KadRunnerPlugin::ProvidesResults)) {
            continue;
        }
        const QString pluginId = entry.plugin->id();
        const QVariantList items = entry.plugin->queryResults(query);
        for (const QVariant &itemVar : items) {
            QVariantMap map = itemVar.toMap();
            map.insert(QStringLiteral("pluginId"), pluginId);
            if (!map.contains(QStringLiteral("resultId"))) {
                map.insert(QStringLiteral("resultId"), map.value(QStringLiteral("id")));
            }
            results.append(map);
        }
    }
    return results;
}

bool PluginManager::activatePluginResult(const QString &pluginId, const QString &resultId)
{
    const LoadedPlugin *entry = findPlugin(pluginId);
    if (!entry || !entry->enabled) {
        return false;
    }
    return entry->plugin->activateResult(resultId);
}

void PluginManager::notifyLauncherShown()
{
    for (const auto &entry : m_plugins) {
        if (entry.enabled) {
            entry.plugin->onLauncherShown();
        }
    }
}

void PluginManager::notifyLauncherHidden()
{
    for (const auto &entry : m_plugins) {
        if (entry.enabled) {
            entry.plugin->onLauncherHidden();
        }
    }
}

void PluginManager::setPluginEnabled(const QString &id, bool enabled)
{
    LoadedPlugin *entry = findPlugin(id);
    if (!entry || entry->enabled == enabled) {
        return;
    }
    entry->enabled = enabled;
    if (!enabled && m_activeReplacePluginId == id) {
        m_activeReplacePluginId.clear();
    }
    saveSettingsFile();
    updateQuery(m_lastQuery);
    emit pluginsChanged();
    emit activePluginsChanged();
}

void PluginManager::setPluginDisplayMode(const QString &id, const QString &mode)
{
    LoadedPlugin *entry = findPlugin(id);
    if (!entry || entry->displayMode == mode) {
        return;
    }
    if (mode != QLatin1String("on_keyword") &&
        mode != QLatin1String("pinned_below") &&
        mode != QLatin1String("results_only")) {
        return;
    }
    entry->displayMode = mode;
    saveSettingsFile();
    updateQuery(m_lastQuery);
    emit pluginsChanged();
    emit activePluginsChanged();
}

void PluginManager::setPluginKeyword(const QString &id, const QString &keyword)
{
    LoadedPlugin *entry = findPlugin(id);
    if (!entry) {
        return;
    }
    const QString cleaned = keyword.trimmed();
    if (entry->keyword == cleaned) {
        return;
    }
    entry->keyword = cleaned;
    saveSettingsFile();
    updateQuery(m_lastQuery);
    emit pluginsChanged();
    emit activePluginsChanged();
}

void PluginManager::updatePluginConfig(const QString &id, const QVariantMap &config)
{
    LoadedPlugin *entry = findPlugin(id);
    if (!entry) {
        return;
    }
    entry->config = mergeConfig(entry->plugin->defaultConfig(), QJsonObject::fromVariantMap(config));
    entry->plugin->applyConfig(entry->config);
    saveSettingsFile();
    emit pluginsChanged();
}

void PluginManager::onControllerConfigUpdated(const QJsonObject &config)
{
    QObject *src = sender();
    if (!src) {
        return;
    }
    for (auto &entry : m_plugins) {
        if (entry.plugin->controller() == src) {
            entry.config = mergeConfig(entry.plugin->defaultConfig(), config);
            saveSettingsFile();
            emit pluginsChanged();
            return;
        }
    }
}

PluginManager::LoadedPlugin *PluginManager::findPlugin(const QString &id)
{
    for (auto &entry : m_plugins) {
        if (entry.plugin->id() == id) {
            return &entry;
        }
    }
    return nullptr;
}

const PluginManager::LoadedPlugin *PluginManager::findPlugin(const QString &id) const
{
    for (const auto &entry : m_plugins) {
        if (entry.plugin->id() == id) {
            return &entry;
        }
    }
    return nullptr;
}

QVariantMap PluginManager::toVariantMap(const LoadedPlugin &entry) const
{
    const auto caps = entry.plugin->capabilities();
    QVariantMap map;
    map.insert(QStringLiteral("id"), entry.plugin->id());
    map.insert(QStringLiteral("name"), entry.plugin->name());
    map.insert(QStringLiteral("description"), entry.plugin->description());
    map.insert(QStringLiteral("iconName"), entry.plugin->iconName());
    map.insert(QStringLiteral("enabled"), entry.enabled);
    map.insert(QStringLiteral("displayMode"), entry.displayMode);
    map.insert(QStringLiteral("keyword"), entry.keyword);
    map.insert(QStringLiteral("hasResults"), caps.testFlag(KadRunnerPlugin::ProvidesResults));
    map.insert(QStringLiteral("hasView"), caps.testFlag(KadRunnerPlugin::ProvidesView));
    map.insert(QStringLiteral("hasConfig"), caps.testFlag(KadRunnerPlugin::ProvidesConfig));
    map.insert(QStringLiteral("viewQmlUrl"), entry.plugin->viewQmlUrl());
    map.insert(QStringLiteral("configQmlUrl"), entry.plugin->configQmlUrl());
    map.insert(QStringLiteral("controller"), QVariant::fromValue(entry.plugin->controller()));
    map.insert(QStringLiteral("config"), entry.config.toVariantMap());
    return map;
}

QJsonObject PluginManager::mergeConfig(const QJsonObject &defaults, const QJsonObject &saved) const
{
    QJsonObject merged = defaults;
    for (auto it = saved.constBegin(); it != saved.constEnd(); ++it) {
        merged.insert(it.key(), it.value());
    }
    return merged;
}

void PluginManager::loadSettingsFile()
{
    QFile f(m_cfgPath);
    if (!f.open(QIODevice::ReadOnly)) {
        return;
    }
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
    if (doc.isObject()) {
        m_savedRoot = doc.object();
    }
}

void PluginManager::saveSettingsFile() const
{
    QJsonObject root = m_savedRoot;
    for (const auto &entry : m_plugins) {
        QJsonObject obj;
        obj.insert(QStringLiteral("enabled"), entry.enabled);
        obj.insert(QStringLiteral("displayMode"), entry.displayMode);
        obj.insert(QStringLiteral("keyword"), entry.keyword);
        obj.insert(QStringLiteral("config"), entry.config);
        root.insert(entry.plugin->id(), obj);
    }

    QFile f(m_cfgPath);
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        f.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    }
}
