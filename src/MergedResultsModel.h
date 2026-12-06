#pragma once

#include <QAbstractListModel>
#include <QPair>
#include <QString>
#include <QVariantList>

namespace KRunner {
class ResultsModel;
}

class PluginManager;

/**
 * Combines enabled plugin result rows with KRunner::ResultsModel rows and
 * clears KRunner queries when a full-view plugin takes over.
 */
class MergedResultsModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(QString queryString READ queryString WRITE setQueryString NOTIFY queryStringChanged)

public:
    enum Roles {
        DecorationRole = Qt::DecorationRole,
        DisplayRole = Qt::DisplayRole,
        SubtextRole = Qt::UserRole + 1,
        CategoryRole = Qt::UserRole + 2,
    };

    explicit MergedResultsModel(KRunner::ResultsModel *krunner,
                                PluginManager *plugins,
                                QObject *parent = nullptr);

    QString queryString() const { return m_queryString; }
    void setQueryString(const QString &query);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool isPluginRow(int row) const;
    QPair<QString, QString> pluginResultAt(int row) const;
    int toKRunnerRow(int row) const;
    void clear();

Q_SIGNALS:
    void queryStringChanged();

private:
    void resetModel();

    KRunner::ResultsModel *m_krunner = nullptr;
    PluginManager *m_plugins = nullptr;
    QString m_queryString;
    QVariantList m_pluginResults;
    bool m_suppressSignals = false;
};
