#include "MainWindow.hpp"
#include "GraphCanvas.hpp"
#include "GraphTableModel.hpp"
#include "Experiment.hpp"
#include "Input.hpp"
#include "../src/Route.tpp"

#include <QtWidgets>
#include <QtConcurrent/QtConcurrentRun>
#include <sstream>

MainWindow::MainWindow() {
    setObjectName("root");
    setAttribute(Qt::WA_StyledBackground);

    setWindowTitle("Маршрут курьера  /  ЛР-3");
    resize(1100, 730);

    QFile style(":/gui/style.qss");

    if (style.open(QIODevice::ReadOnly))
        setStyleSheet(QString::fromUtf8(style.readAll()));

    auto* layout = new QHBoxLayout(this);

    panel = new QFrame;
    panel->setObjectName("panel");
    panel->setFixedWidth(310);

    layout->addWidget(panel);

    auto* right = new QVBoxLayout;
    right->setContentsMargins(12, 10, 12, 8);

    layout->addLayout(right, 1);

    buildResults(right);
    buildControls();

    connect(
        &watcher,
        &QFutureWatcher<QString>::finished,
        this,
        &MainWindow::finishComparison
    );

    execute(false);
}

void MainWindow::buildControls() {
    auto* side = new QVBoxLayout(panel);

    side->setContentsMargins(16, 14, 16, 14);
    side->setSpacing(8);

    auto heading = [side](QString text) {
        auto* label = new QLabel(text);
        label->setObjectName("section");
        side->addWidget(label);
    };

    auto spin = [](QString name, int min, int max, int value) {
        auto* s = new QSpinBox;

        s->setObjectName(name);
        s->setRange(min, max);
        s->setValue(value);

        return s;
    };

    heading("Планирование доставки");

    algorithm = new QComboBox;
    algorithm->setObjectName("algorithm");

    algorithm->addItems({
        "Остов сети · Прим",
        "Остов сети · Краскал",
        "Зоны доставки · BFS",
        "Маршрут · Дейкстра"
    });

    algorithm->setCurrentIndex(3);

    side->addWidget(algorithm);

    auto* stops = new QWidget;
    auto* row = new QHBoxLayout(stops);

    row->setContentsMargins(0, 0, 0, 0);

    from = spin("from", 0, 6, 0);
    to = spin("to", 0, 6, 4);

    row->addWidget(new QLabel("Откуда"));
    row->addWidget(from, 1);

    row->addWidget(new QLabel("Куда"));
    row->addWidget(to, 1);

    side->addWidget(stops);

    heading("Сеть дорог");

    mode = new QComboBox;
    mode->setObjectName("mode");

    mode->addItem("Своя карта");
    mode->addItem("Линия", "path");
    mode->addItem("Кольцо", "cycle");
    mode->addItem("Склад и пункты", "star");
    mode->addItem("Все со всеми", "full");

    side->addWidget(mode);

    n = spin("vertices", 0, 100000, 7);
    seed = spin("seed", 0, 1000000000, 42);

    auto* form = new QFormLayout;

    form->addRow("Пунктов", n);
    form->addRow("Зерно генератора", seed);

    form->setRowVisible(seed, false);

    side->addLayout(form);

    auto* hint = new QLabel("Откуда   Куда   Время, мин");

    side->addWidget(hint);

    input = new QPlainTextEdit;

    input->setPlainText(
        "0 1 4\n"
        "1 2 2\n"
        "2 3 6\n"
        "3 4 3\n"
        "4 5 5\n"
        "5 6 8\n"
        "6 0 7\n"
        "0 5 3\n"
        "1 3 5\n"
        "1 5 3\n"
        "0 4 15"
    );

    input->setMinimumHeight(80);
    input->setLineWrapMode(QPlainTextEdit::NoWrap);

    side->addWidget(input, 1);

    auto* tip = new QLabel(
        "Пункты с 0. Дороги двусторонние."
    );

    tip->setWordWrap(true);

    side->addWidget(tip);

    const int spacer = side->count();

    side->addStretch(0);

    auto* run = new QPushButton("Построить маршрут");

    run->setObjectName("run");

    side->addWidget(run);

    heading("Сравнение остовов");

    repeats = spin("repeats", 1, 100, 5);

    auto* options = new QFormLayout;

    options->addRow("Повторы", repeats);

    side->addLayout(options);

    auto* bench = new QPushButton(
        "Сравнить Прима и Краскала"
    );

    bench->setObjectName("compare");

    side->addWidget(bench);

    save = new QPushButton("Сохранить замеры в CSV");

    save->setObjectName("save");
    save->setEnabled(false);

    side->addWidget(save);

    auto pending = [this] {
        status->setText(
            "Параметры изменены. Запусти расчёт заново."
        );
    };

    connect(
        algorithm,
        &QComboBox::currentIndexChanged,
        this,
        [=](int i) {
            stops->setVisible(i == 3);

            run->setText(
                i == 3
                    ? "Построить маршрут"
                    : "Рассчитать"
            );

            pending();
        }
    );

    connect(
        from,
        &QSpinBox::valueChanged,
        this,
        pending
    );

    connect(
        to,
        &QSpinBox::valueChanged,
        this,
        pending
    );

    connect(
        n,
        &QSpinBox::valueChanged,
        this,
        [this](int count) {
            from->setMaximum(std::max(0, count - 1));
            to->setMaximum(std::max(0, count - 1));

            markChanged();
        }
    );

    connect(
        mode,
        &QComboBox::currentIndexChanged,
        this,
        [=, this](int i) {
            input->setVisible(i == 0);
            hint->setVisible(i == 0);

            tip->setText(
                i == 0
                    ? "Пункты с 0. Дороги двусторонние."
                    : "Время проезда от 1 до 100 мин."
            );

            side->setStretch(spacer, i == 0 ? 0 : 1);

            form->setRowVisible(seed, i != 0);

            markChanged();
        }
    );

    connect(
        input,
        &QPlainTextEdit::textChanged,
        this,
        &MainWindow::markChanged
    );

    connect(
        seed,
        &QSpinBox::valueChanged,
        this,
        &MainWindow::markChanged
    );

    connect(
        run,
        &QPushButton::clicked,
        this,
        [this] {
            execute(false);
        }
    );

    connect(
        bench,
        &QPushButton::clicked,
        this,
        [this] {
            execute(true);
        }
    );

    connect(
        save,
        &QPushButton::clicked,
        this,
        &MainWindow::exportCsv
    );
}

void MainWindow::buildResults(QVBoxLayout* right) {
    summary = new QLabel;

    summary->setObjectName("title");
    summary->setWordWrap(true);

    info = new QLabel;
    info->setWordWrap(true);

    right->addWidget(summary);
    right->addWidget(info);

    tabs = new QTabWidget;

    canvas = new GraphCanvas;
    canvas->setMinimumSize(320, 220);

    tabs->addTab(canvas, "Карта");

    source = new GraphTableModel(this);
    result = new GraphTableModel(this);

    addTable(source, "Все дороги");
    addTable(result, "Маршрут");

    runs = new QTableWidget(0, 5);

    runs->setAlternatingRowColors(true);

    runs->setHorizontalHeaderLabels({
        "Порядок",
        "Повтор",
        "Прим, нс",
        "Краскал, нс",
        "Остов, мин"
    });

    runs->horizontalHeader()->setSectionResizeMode(
        QHeaderView::Stretch
    );

    runs->verticalHeader()->hide();

    runs->setEditTriggers(
        QAbstractItemView::NoEditTriggers
    );

    tabs->addTab(runs, "Замеры");

    right->addWidget(tabs, 1);

    status = new QLabel;

    status->setWordWrap(true);
    status->setTextFormat(Qt::PlainText);

    right->addWidget(status);
}

void MainWindow::addTable(
    GraphTableModel* model,
    const QString& title
) {
    auto* view = new QTableView;

    view->setModel(model);

    view->horizontalHeader()->setSectionResizeMode(
        QHeaderView::Stretch
    );

    view->verticalHeader()->hide();
    view->setAlternatingRowColors(true);

    tabs->addTab(view, title);
}

void MainWindow::markChanged() {
    dirty = true;

    save->setEnabled(false);

    status->setText(
        "Карта изменена. Запусти расчёт заново."
    );
}

lab::Graph<double> MainWindow::buildGraph() const {
    if (mode->currentIndex() != 0) {
        return lab::generate(
            mode->currentData().toString().toStdString(),
            n->value(),
            seed->value()
        );
    }

    const auto text = input->toPlainText().trimmed();

    std::istringstream stream(text.toStdString());

    const int count = text.isEmpty()
        ? 0
        : static_cast<int>(text.count('\n')) + 1;

    auto g = lab::readGraph(
        stream,
        n->value(),
        count
    );

    for (auto e : g.edges()) {
        if (e.weight < 0)
            throw std::invalid_argument(
                "Время не может быть отрицательным."
            );
    }

    return g;
}

void MainWindow::execute(bool compareBoth) {
    try {
        if (dirty) {
            graph = std::make_shared<lab::Graph<double>>(
                buildGraph()
            );

            canvas->setGraph(graph);

            source->setEdges(graph->edges());

            runs->setRowCount(0);

            csv.clear();

            dirty = false;
        }

        showResult();

        if (compareBoth)
            startComparison();

    } catch (const std::exception& e) {
        panel->setEnabled(true);

        status->setText(
            "Проверь карту. " + QString::fromUtf8(e.what())
        );
    }
}

void MainWindow::showResult() {
    const int selected = algorithm->currentIndex();

    const auto network = QString(
        "Пунктов %1   ·   Дорог %2"
    ).arg(graph->size()).arg(graph->edges().size());

    if (selected == 3) {
        const int a = from->value();
        const int b = to->value();

        tabs->setTabText(2, "Маршрут");

        if (!graph->size()) {
            canvas->showForest({});
            result->setEdges({});

            summary->setText("Карта пуста");
            info->clear();

            status->setText(
                "Добавь пункты доставки."
            );

        } else {
            auto [path, ns] = lab::timed([&] {
                return lab::fastestRoute(*graph, a, b);
            });

            QString route = QString::number(a);

            if (path) {
                for (auto e : *path) {
                    if (route.size() > 55) {
                        route += " → … → " + QString::number(b);
                        break;
                    }

                    route += " → " + QString::number(e.to);
                }

                summary->setText(
                    QString("Быстрейший маршрут курьера  ·  %1 мин")
                        .arg(
                            static_cast<double>(lab::cost(*path)),
                            0,
                            'g',
                            12
                        )
                );

                info->setText(
                    route +
                    QString("     ·     Дейкстра  %1 нс").arg(ns)
                );

                status->setText(
                    a == b
                        ? "Курьер уже на месте."
                        : "Синий — старт, оранжевый — финиш. "
                          "Зелёным выделен путь курьера."
                );

            } else {
                summary->setText("Маршрут недоступен");

                info->setText(
                    QString("Между пунктами %1 и %2 нет пути.")
                        .arg(a)
                        .arg(b)
                );

                status->setText(
                    "Проверь зоны доставки или добавь дорогу."
                );
            }

            auto edges = path.value_or(lab::Forest<double>{});

            canvas->showForest(edges, a, b);

            result->setEdges(std::move(edges));
        }

    } else if (selected == 2) {
        auto [groups, ns] = lab::timed([&] {
            return lab::components(*graph);
        });

        std::vector<int> ids(graph->size());

        for (int i = 0; i < static_cast<int>(groups.size()); ++i)
            for (int v : groups[i])
                ids[v] = i;

        canvas->showComponents(ids);

        result->setComponents(std::move(ids));

        tabs->setTabText(2, "Зоны");

        summary->setText(
            QString("Зон доставки  ·  %1")
                .arg(groups.size())
        );

        info->setText(
            network +
            QString("   ·   BFS  %1 нс").arg(ns)
        );

        status->setText(
            "Внутри одной зоны между любыми двумя пунктами есть путь."
        );

    } else {
        auto [forest, ns] = lab::timed([&] {
            return selected == 0
                ? lab::prim(*graph)
                : lab::kruskal(*graph);
        });

        tabs->setTabText(2, "Остов");

        summary->setText(
            algorithm->currentText() +
            QString("  ·  %1 мин")
                .arg(
                    static_cast<double>(lab::cost(forest)),
                    0,
                    'g',
                    12
                )
        );

        info->setText(
            network +
            QString("   ·   Зон %1   ·   %2 нс")
                .arg(graph->size() - forest.size())
                .arg(ns)
        );

        canvas->showForest(forest);

        result->setEdges(std::move(forest));

        status->setText(
            "Показана сумма времени на выбранных дорогах по всем зонам."
        );
    }

    tabs->setCurrentIndex(canvas->large() ? 2 : 0);

    if (canvas->large())
        status->setText(
            "Для большой сети показана таблица."
        );
}

void MainWindow::startComparison() {
    status->setText(
        "Сравнение Прима и Краскала…"
    );

    save->setEnabled(false);
    panel->setEnabled(false);

    watcher.setFuture(
        QtConcurrent::run(
            [g = graph, count = repeats->value()] {
                std::ostringstream stream;

                lab::compare(*g, count, stream);

                return QString::fromStdString(
                    stream.str()
                );
            }
        )
    );
}

void MainWindow::finishComparison() {
    panel->setEnabled(true);

    try {
        const auto text = watcher.result();

        const auto rows = text.split(
            '\n',
            Qt::SkipEmptyParts
        );

        runs->setRowCount(rows.size() - 1);

        for (int i = 1; i < rows.size(); ++i) {
            const auto cells = rows[i].split(',');

            for (int j = 0; j < runs->columnCount(); ++j) {
                runs->setItem(
                    i - 1,
                    j,
                    new QTableWidgetItem(cells.value(j + 2))
                );
            }
        }

        csv = text.toUtf8();

        tabs->setCurrentWidget(runs);

        save->setEnabled(true);

        status->setText(
            "Прим и Краскал дали одинаковые наборы времён проезда."
        );

    } catch (...) {
        status->setText(
            "Сравнение не удалось."
        );
    }
}

void MainWindow::exportCsv() {
    const auto path = QFileDialog::getSaveFileName(
        this,
        "Сохранить замеры",
        "results.csv",
        "CSV (*.csv)"
    );

    if (path.isEmpty())
        return;

    QSaveFile file(path);

    if (
        file.open(QIODevice::WriteOnly) &&
        file.write(csv) == csv.size() &&
        file.commit()
    ) {
        status->setText("Сохранено в " + path);
    } else {
        status->setText(file.errorString());
    }
}