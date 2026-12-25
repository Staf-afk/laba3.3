#pragma once

#include "Graph.hpp"
#include <QFutureWatcher>
#include <QWidget>
#include <memory>

class GraphCanvas;
class GraphTableModel;
class QComboBox;
class QFrame;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
class QTableWidget;
class QTabWidget;
class QVBoxLayout;

class MainWindow final : public QWidget {
public:
    MainWindow();

private:
    void buildControls();
    void buildResults(QVBoxLayout* right);
    void addTable(GraphTableModel* model, const QString& title);

    void markChanged();

    lab::Graph<double> buildGraph() const;

    void execute(bool compareBoth);
    void showResult();

    void startComparison();
    void finishComparison();
    void exportCsv();

    std::shared_ptr<const lab::Graph<double>> graph;

    QFrame* panel;
    GraphCanvas* canvas;

    QComboBox* mode;
    QComboBox* algorithm;

    QSpinBox* n;
    QSpinBox* from;
    QSpinBox* to;
    QSpinBox* seed;
    QSpinBox* repeats;

    QPlainTextEdit* input;

    QPushButton* save;
    QTabWidget* tabs;

    QLabel* summary;
    QLabel* info;
    QLabel* status;

    GraphTableModel* source;
    GraphTableModel* result;

    QTableWidget* runs;

    QFutureWatcher<QString> watcher;

    QByteArray csv;

    bool dirty = true;
};