#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QTextEdit>
#include <QChartView>
#include <QLineSeries>
#include <QValueAxis>
#include "async_controller.h"


class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onStartStopClicked();
    void onReadDataClicked();
    void onClearClicked();
    void onDataReceived(int size);
    void onErrorOccurred(AsyncController::ErrorCode error);
    void updateStatistics();

private:
    void setupUI();
       void setupCharts();
       void setupConnections();
       void updateCharts(int availableBytes); // Добавь параметр

    // UI элементы
    QPushButton *m_startStopButton;
    QPushButton *m_readDataButton;
    QPushButton *m_clearButton;
    QLabel *m_statusLabel;
    QLabel *m_statsLabel;
    QTextEdit *m_dataDisplay;

    // Графики
    QChartView *m_throughputChartView;
    QChartView *m_packetSizeChartView;
    QChartView *m_bufferSizeChartView;
    QLineSeries *m_throughputSeries;
    QLineSeries *m_packetSizeSeries;
    QLineSeries *m_bufferSizeSeries;

    // Контроллер
    AsyncController m_controller;

    // Статистика
    int m_totalPackets;
    qint64 m_lastUpdateTime;
    QVector<double> m_throughputHistory;
    QVector<double> m_packetSizeHistory;
    QVector<double> m_bufferSizeHistory;

    QTimer *m_statsTimer;
};

#endif // MAINWINDOW_H
