#pragma once

#include <KRunner/ResultsModel>
#include <QObject>

#include "HistoryModel.h"
#include "MergedResultsModel.h"
#include "PluginManager.h"

class QQmlComponent;
class QQuickWindow;

/**
 * Bridges MergedResultsModel, KRunner::ResultsModel, HistoryModel, and PluginManager
 * to QML, and manages creating/destroying the LayerShellQt overlay window on demand.
 */
class RunnerBridge : public QObject
{
    Q_OBJECT
    Q_PROPERTY(MergedResultsModel *model READ model CONSTANT)
    Q_PROPERTY(HistoryModel *historyModel READ historyModel CONSTANT)
    Q_PROPERTY(PluginManager *pluginManager READ pluginManager CONSTANT)

public:
    explicit RunnerBridge(KRunner::ResultsModel *krunnerModel,
                          MergedResultsModel *mergedModel,
                          HistoryModel *history,
                          PluginManager *pluginManager,
                          QQmlComponent *windowComponent,
                          QObject *parent = nullptr);

    MergedResultsModel *model() const { return m_mergedModel; }
    HistoryModel *historyModel() const { return m_history; }
    PluginManager *pluginManager() const { return m_pluginManager; }

    Q_INVOKABLE bool runRow(int row);
    Q_INVOKABLE bool runHistoryRow(int row);
    Q_INVOKABLE void hide();
    Q_INVOKABLE void show();
    Q_INVOKABLE void moveBy(int dx, int dy);
    Q_INVOKABLE void resetPosition();
    Q_INVOKABLE void setDesignMode(bool enabled);
    Q_INVOKABLE int activeScreenWidth() const;
    Q_INVOKABLE int activeScreenHeight() const;
    void toggle();

Q_SIGNALS:
    void shown();

private:
    void applyLayerGeometry();
    KRunner::ResultsModel *m_krunnerModel = nullptr;
    MergedResultsModel *m_mergedModel = nullptr;
    HistoryModel *m_history = nullptr;
    PluginManager *m_pluginManager = nullptr;
    QQmlComponent *m_windowComponent = nullptr;
    QQuickWindow *m_window = nullptr;
    bool m_closing = false;
};
