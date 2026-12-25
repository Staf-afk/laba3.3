#include "GraphCanvas.hpp"

#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>

#include <algorithm>
#include <cmath>
#include <map>
#include <numbers>
#include <ranges>
#include <set>
#include <tuple>
#include <utility>

void GraphCanvas::setGraph(
    std::shared_ptr<const lab::Graph<double>> next
) {
    graph = std::move(next);

    origin = destination = -1;

    group.clear();
    forest.clear();

    arrange();
    update();
}

void GraphCanvas::showForest(
    lab::Forest<double> edges,
    int start,
    int finish
) {
    origin = start;
    destination = finish;

    group.clear();

    forest = std::move(edges);

    update();
}

void GraphCanvas::showComponents(std::vector<int> ids) {
    origin = destination = -1;

    forest.clear();

    group = std::move(ids);

    update();
}

bool GraphCanvas::large() const {
    return graph &&
        (graph->size() > 40 || graph->edges().size() > 150);
}

void GraphCanvas::arrange() {
    points.clear();

    drag = -1;

    if (!graph || large())
        return;

    const int n = graph->size();

    for (int i = 0; i < n; ++i) {
        const double a = 2 * std::numbers::pi * i / n;

        points.push_back(
            QPointF(width(), height()) / 2 +
            QPointF(
                std::sin(a) * width(),
                -std::cos(a) * height()
            ) * (n == 1 ? 0.0 : 0.36)
        );
    }
}

void GraphCanvas::resizeEvent(QResizeEvent*) {
    arrange();
}

void GraphCanvas::mousePressEvent(QMouseEvent* e) {
    for (int i = 0; i < static_cast<int>(points.size()); ++i) {
        if (QLineF(e->position(), points[i]).length() <= 19)
            drag = i;
    }
}

void GraphCanvas::mouseMoveEvent(QMouseEvent* e) {
    if (drag < 0)
        return;

    points[drag] = QPointF(
        std::clamp(
            e->position().x(),
            21.0,
            static_cast<double>(width() - 21)
        ),
        std::clamp(
            e->position().y(),
            21.0,
            static_cast<double>(height() - 21)
        )
    );

    update();
}

void GraphCanvas::mouseReleaseEvent(QMouseEvent*) {
    drag = -1;
}

void GraphCanvas::paintEvent(QPaintEvent*) {
    QPainter p(this);

    p.setRenderHint(QPainter::Antialiasing);

    p.fillRect(rect(), QColor("#f8fafc"));

    if (!graph || points.empty()) {
        p.setPen(QColor("#425870"));

        p.drawText(
            rect(),
            Qt::AlignCenter,
            graph && large()
                ? "Большая сеть — см. таблицы"
                : "Добавь пункты доставки"
        );

        return;
    }

    p.setPen(QColor("#dce4ec"));

    for (int x = 12; x < width(); x += 22)
        for (int y = 12; y < height(); y += 22)
            p.drawPoint(x, y);

    auto key = [](auto e) {
        return std::tuple{
            std::min(e.from, e.to),
            std::max(e.from, e.to),
            e.weight
        };
    };

    std::multiset<std::tuple<int, int, double>> selected;

    for (auto e : forest)
        selected.insert(key(e));

    std::map<std::pair<int, int>, int> count;

    struct Line {
        QPainterPath path;
        double weight;
        bool active;
    };

    std::vector<Line> lines;

    for (auto e : graph->edges()) {
        auto [u, v, w] = key(e);

        auto it = selected.find(key(e));

        const bool active = it != selected.end();

        if (active)
            selected.erase(it);

        auto a = points[u];
        auto b = points[v];

        const int i = count[{u, v}]++;

        const double bend =
            (i % 2 ? 1 : -1) *
            ((i + 1) / 2) *
            62.0;

        auto normal = QLineF(a, b).normalVector();

        if (!normal.isNull())
            normal = normal.unitVector();

        QPainterPath path(a);

        path.quadTo(
            (a + b) / 2 +
            (normal.p2() - normal.p1()) * bend,
            b
        );

        lines.push_back({path, w, active});
    }

    std::ranges::sort(lines, {}, &Line::active);

    const QColor teal("#008775");

    for (const auto& l : lines) {
        p.setPen(
            QPen(
                l.active ? teal : QColor("#adbccc"),
                l.active ? 4 : 1.6
            )
        );

        p.drawPath(l.path);
    }

    std::vector<QRectF> used;

    for (auto point : points) {
        used.emplace_back(
            point - QPointF(21, 21),
            QSizeF(42, 42)
        );
    }

    for (const auto& l : std::views::reverse(lines)) {
        if (lines.size() > 24 && !l.active)
            continue;

        const QString s =
            QString::number(l.weight, 'g', 8) + " мин";

        QRectF box(
            0,
            0,
            p.fontMetrics().horizontalAdvance(s) + 14,
            23
        );

        for (double t : {0.5, 0.35, 0.65, 0.23, 0.77, 0.5}) {
            box.moveCenter(
                l.path.pointAtPercent(t)
            );

            if (std::ranges::none_of(
                used,
                [&](auto r) {
                    return r.intersects(box);
                }
            )) {
                break;
            }
        }

        used.push_back(
            box.adjusted(-3, -3, 3, 3)
        );

        p.setPen(Qt::NoPen);

        p.setBrush(
            l.active ? teal : QColor("#e6ecf2")
        );

        p.drawRoundedRect(box, 6, 6);

        p.setPen(
            l.active
                ? QColor("white")
                : QColor("#425870")
        );

        p.drawText(box, Qt::AlignCenter, s);
    }

    for (int i = 0; i < static_cast<int>(points.size()); ++i) {
        p.setPen(QPen(Qt::white, 3));

        QColor fill = group.empty()
            ? QColor("#193653")
            : QColor::fromHsv(
                group[i] * 137 % 360,
                185,
                155
            );

        if (i == origin)
            fill = QColor("#175fc1");

        if (i == destination)
            fill = QColor("#b94514");

        p.setBrush(fill);

        p.drawEllipse(points[i], 19, 19);

        p.setPen(Qt::white);

        p.drawText(
            QRectF(
                points[i] - QPointF(18, 18),
                QSizeF(36, 36)
            ),
            Qt::AlignCenter,
            QString::number(i)
        );
    }
}