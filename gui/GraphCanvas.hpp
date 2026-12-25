#pragma once

#include "Algorithms.hpp"
#include <QWidget>
#include <memory>

class GraphCanvas final : public QWidget {
public:
    using QWidget::QWidget;

    void setGraph(
        std::shared_ptr<const lab::Graph<double>> graph
    );

    void showForest(
        lab::Forest<double> edges,
        int start = -1,
        int finish = -1
    );

    void showComponents(std::vector<int> ids);

    bool large() const;

protected:
    void resizeEvent(QResizeEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
    void mouseMoveEvent(QMouseEvent*) override;
    void mouseReleaseEvent(QMouseEvent*) override;
    void paintEvent(QPaintEvent*) override;

private:
    void arrange();

    std::shared_ptr<const lab::Graph<double>> graph;

    lab::Forest<double> forest;

    std::vector<int> group;
    std::vector<QPointF> points;

    int origin = -1;
    int destination = -1;
    int drag = -1;
};