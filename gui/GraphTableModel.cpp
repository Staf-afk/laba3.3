#include "GraphTableModel.hpp"

#include <QStringList>
#include <utility>

void GraphTableModel::setEdges(lab::Forest<double> edges) {
    beginResetModel();

    rows = std::move(edges);

    endResetModel();
}

void GraphTableModel::setComponents(std::vector<int> ids) {
    beginResetModel();

    rows = std::move(ids);

    endResetModel();
}

int GraphTableModel::rowCount(
    const QModelIndex& parent
) const {
    if (parent.isValid())
        return 0;

    return std::visit(
        [](const auto& items) {
            return static_cast<int>(items.size());
        },
        rows
    );
}

int GraphTableModel::columnCount(
    const QModelIndex& parent
) const {
    if (parent.isValid())
        return 0;

    return std::holds_alternative<lab::Forest<double>>(rows)
        ? 3
        : 2;
}

QVariant GraphTableModel::headerData(
    int section,
    Qt::Orientation orientation,
    int role
) const {
    if (role != Qt::DisplayRole ||
        orientation != Qt::Horizontal)
        return {};

    return columnCount() == 3
        ? QStringList{
            "Откуда",
            "Куда",
            "Время, мин"
        }.value(section)
        : QStringList{
            "Пункт",
            "Зона доставки"
        }.value(section);
}

QVariant GraphTableModel::data(
    const QModelIndex& index,
    int role
) const {
    if (!index.isValid() || role != Qt::DisplayRole)
        return {};

    const int row = index.row();
    const int column = index.column();

    if (const auto* ids = std::get_if<std::vector<int>>(&rows))
        return column == 0
            ? row
            : (*ids)[row] + 1;

    const auto& edge =
        std::get<lab::Forest<double>>(rows)[row];

    if (column == 2)
        return QString::number(edge.weight, 'g', 15);

    return column == 0
        ? edge.from
        : edge.to;
}