#pragma once

#include "Algorithms.hpp"

#include <QAbstractTableModel>
#include <variant>

class GraphTableModel final : public QAbstractTableModel {
public:
    using QAbstractTableModel::QAbstractTableModel;

    void setEdges(lab::Forest<double> edges);

    void setComponents(std::vector<int> ids);

    int rowCount(
        const QModelIndex& parent = {}
    ) const override;

    int columnCount(
        const QModelIndex& parent = {}
    ) const override;

    QVariant headerData(
        int section,
        Qt::Orientation orientation,
        int role
    ) const override;

    QVariant data(
        const QModelIndex& index,
        int role
    ) const override;

private:
    std::variant<
        lab::Forest<double>,
        std::vector<int>
    > rows;
};