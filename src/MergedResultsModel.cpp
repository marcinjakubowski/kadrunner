#include "MergedResultsModel.h"
#include "PluginManager.h"

#include <KRunner/ResultsModel>

MergedResultsModel::MergedResultsModel(KRunner::ResultsModel *krunner,
                                           PluginManager *plugins,
                                           QObject *parent)
    : QAbstractListModel(parent)
    , m_krunner(krunner)
    , m_plugins(plugins)
{
    connect(m_krunner, &QAbstractItemModel::rowsInserted, this, &MergedResultsModel::resetModel);
    connect(m_krunner, &QAbstractItemModel::rowsRemoved, this, &MergedResultsModel::resetModel);
    connect(m_krunner, &QAbstractItemModel::modelReset, this, &MergedResultsModel::resetModel);
    connect(m_krunner, &QAbstractItemModel::layoutChanged, this, &MergedResultsModel::resetModel);
    connect(m_krunner, &QAbstractItemModel::dataChanged, this, &MergedResultsModel::resetModel);
}

void MergedResultsModel::setQueryString(const QString &query)
{
    if (m_queryString == query) {
        return;
    }
    m_queryString = query;
    m_plugins->updateQuery(query);

    beginResetModel();
    m_suppressSignals = true;
    if (m_plugins->hasActiveReplacePlugin()) {
        m_pluginResults.clear();
        m_krunner->setQueryString(QString());
        m_krunner->clear();
    } else {
        m_pluginResults = m_plugins->queryPluginResults(query);
        m_krunner->setQueryString(query);
    }
    m_suppressSignals = false;
    endResetModel();

    emit queryStringChanged();
}

int MergedResultsModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid() || m_plugins->hasActiveReplacePlugin()) {
        return 0;
    }
    return static_cast<int>(m_pluginResults.size()) + m_krunner->rowCount();
}

QVariant MergedResultsModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= rowCount()) {
        return {};
    }
    const int row = index.row();
    const int pluginCount = static_cast<int>(m_pluginResults.size());
    if (row < pluginCount) {
        const QVariantMap map = m_pluginResults.at(row).toMap();
        switch (role) {
        case DisplayRole:
            return map.value(QStringLiteral("display"));
        case DecorationRole:
            return map.value(QStringLiteral("decoration"));
        case SubtextRole:
            return map.value(QStringLiteral("subtext"));
        case CategoryRole:
            return map.value(QStringLiteral("category"));
        default:
            return {};
        }
    }

    const QModelIndex kIdx = m_krunner->index(row - pluginCount, 0);
    switch (role) {
    case DisplayRole:
        return m_krunner->data(kIdx, Qt::DisplayRole);
    case DecorationRole:
        return m_krunner->data(kIdx, Qt::DecorationRole);
    case SubtextRole:
        return m_krunner->data(kIdx, KRunner::ResultsModel::SubtextRole);
    case CategoryRole:
        return m_krunner->data(kIdx, KRunner::ResultsModel::CategoryRole);
    default:
        return {};
    }
}

QHash<int, QByteArray> MergedResultsModel::roleNames() const
{
    return {
        {DisplayRole, "display"},
        {DecorationRole, "decoration"},
        {SubtextRole, "subtext"},
        {CategoryRole, "category"},
    };
}

bool MergedResultsModel::isPluginRow(int row) const
{
    return row >= 0 && row < static_cast<int>(m_pluginResults.size());
}

QPair<QString, QString> MergedResultsModel::pluginResultAt(int row) const
{
    if (!isPluginRow(row)) {
        return {};
    }
    const QVariantMap map = m_pluginResults.at(row).toMap();
    return {map.value(QStringLiteral("pluginId")).toString(),
            map.value(QStringLiteral("resultId")).toString()};
}

int MergedResultsModel::toKRunnerRow(int row) const
{
    return row - static_cast<int>(m_pluginResults.size());
}

void MergedResultsModel::clear()
{
    beginResetModel();
    m_suppressSignals = true;
    m_queryString.clear();
    m_pluginResults.clear();
    m_krunner->setQueryString(QString());
    m_krunner->clear();
    m_suppressSignals = false;
    endResetModel();
    m_plugins->updateQuery(QString());
    emit queryStringChanged();
}

void MergedResultsModel::resetModel()
{
    if (m_suppressSignals) {
        return;
    }
    beginResetModel();
    endResetModel();
}
