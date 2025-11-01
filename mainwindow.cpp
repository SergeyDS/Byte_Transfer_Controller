#include "mainwindow.h"
#include <QDateTime>
#include <QtMath>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_startStopButton(new QPushButton("Запуск устройства"))
    , m_readDataButton(new QPushButton("Чтение данных"))
    , m_clearButton(new QPushButton("Очистить"))
    , m_statusLabel(new QLabel("Статус: Остановлено"))
    , m_statsLabel(new QLabel("Статистика: 0 пакетов, 0 байт в буфере"))
    , m_dataDisplay(new QTextEdit)
    , m_throughputChartView(new QChartView)
    , m_packetSizeChartView(new QChartView)
    , m_bufferSizeChartView(new QChartView)
    , m_throughputSeries(new QLineSeries)
    , m_packetSizeSeries(new QLineSeries)
    , m_bufferSizeSeries(new QLineSeries)
    , m_totalPackets(0)
    , m_lastUpdateTime(QDateTime::currentMSecsSinceEpoch())
    , m_statsTimer(new QTimer(this))
{
    setupUI();
    setupCharts();
    setupConnections();

    m_statsTimer->start(1000); // Обновление статистики каждую секунду
}

MainWindow::~MainWindow()
{
    m_controller.stopDeviceSimulation();
}

void MainWindow::setupUI()
{
    QWidget *centralWidget = new QWidget;
    setCentralWidget(centralWidget);

    QVBoxLayout *mainLayout = new QVBoxLayout;
    centralWidget->setLayout(mainLayout);

    // Панель управления
    QHBoxLayout *controlLayout = new QHBoxLayout;
    controlLayout->addWidget(m_startStopButton);
    controlLayout->addWidget(m_readDataButton);
    controlLayout->addWidget(m_clearButton);
    controlLayout->addStretch();
    controlLayout->addWidget(m_statusLabel);

    mainLayout->addLayout(controlLayout);
    mainLayout->addWidget(m_statsLabel);

    // Layout для трех графиков
    QHBoxLayout *chartsLayout = new QHBoxLayout;
    mainLayout->addLayout(chartsLayout);

    // Первый график - пропускная способность
    QVBoxLayout *chart1Layout = new QVBoxLayout;
    chart1Layout->addWidget(new QLabel("Пропускная способность (байт/сек):"));
    chart1Layout->addWidget(m_throughputChartView);
    chartsLayout->addLayout(chart1Layout);

    // Второй график - размер пакетов
    QVBoxLayout *chart2Layout = new QVBoxLayout;
    chart2Layout->addWidget(new QLabel("Размер пакетов (байт):"));
    chart2Layout->addWidget(m_packetSizeChartView);
    chartsLayout->addLayout(chart2Layout);

    // Третий график - размер буфера
    QVBoxLayout *chart3Layout = new QVBoxLayout;
    chart3Layout->addWidget(new QLabel("Размер буфера (байт):"));
    chart3Layout->addWidget(m_bufferSizeChartView);
    chartsLayout->addLayout(chart3Layout);

    // Отображение данных
    mainLayout->addWidget(new QLabel("Полученные данные:"));
    mainLayout->addWidget(m_dataDisplay);

    m_dataDisplay->setMaximumHeight(150);

    setWindowTitle("Асинхронно-Синхронный Контроллер Ввода");
    resize(1200, 900);
}

void MainWindow::setupCharts()
{
    // График 1: Пропускная способность
    QChart *chart1 = new QChart;
    chart1->setTitle("Пропускная способность");
    chart1->addSeries(m_throughputSeries);

    QValueAxis *axisX1 = new QValueAxis;
    axisX1->setTitleText("Время (сек)");
    axisX1->setRange(0, 60);

    QValueAxis *axisY1 = new QValueAxis;
    axisY1->setTitleText("Байт/сек");
    axisY1->setRange(0, 1000);

    chart1->addAxis(axisX1, Qt::AlignBottom);
    chart1->addAxis(axisY1, Qt::AlignLeft);
    m_throughputSeries->attachAxis(axisX1);
    m_throughputSeries->attachAxis(axisY1);

    m_throughputChartView->setChart(chart1);
    m_throughputChartView->setRenderHint(QPainter::Antialiasing);
    m_throughputChartView->setMinimumSize(400, 300);

    // График 2: Размер пакетов
    QChart *chart2 = new QChart;
    chart2->setTitle("Размер пакетов");
    chart2->addSeries(m_packetSizeSeries);

    QValueAxis *axisX2 = new QValueAxis;
    axisX2->setTitleText("Пакет №");
    axisX2->setRange(0, 50);

    QValueAxis *axisY2 = new QValueAxis;
    axisY2->setTitleText("Байт");
    axisY2->setRange(0, 150);

    chart2->addAxis(axisX2, Qt::AlignBottom);
    chart2->addAxis(axisY2, Qt::AlignLeft);
    m_packetSizeSeries->attachAxis(axisX2);
    m_packetSizeSeries->attachAxis(axisY2);

    m_packetSizeChartView->setChart(chart2);
    m_packetSizeChartView->setRenderHint(QPainter::Antialiasing);
    m_packetSizeChartView->setMinimumSize(400, 300);

    // График 3: Размер буфера
    QChart *chart3 = new QChart;
    chart3->setTitle("Размер буфера");
    chart3->addSeries(m_bufferSizeSeries);

    QValueAxis *axisX3 = new QValueAxis;
    axisX3->setTitleText("Время (сек)");
    axisX3->setRange(0, 60);

    QValueAxis *axisY3 = new QValueAxis;
    axisY3->setTitleText("Байт");
    axisY3->setRange(0, 5000);

    chart3->addAxis(axisX3, Qt::AlignBottom);
    chart3->addAxis(axisY3, Qt::AlignLeft);
    m_bufferSizeSeries->attachAxis(axisX3);
    m_bufferSizeSeries->attachAxis(axisY3);

    m_bufferSizeChartView->setChart(chart3);
    m_bufferSizeChartView->setRenderHint(QPainter::Antialiasing);
    m_bufferSizeChartView->setMinimumSize(400, 300);
}

void MainWindow::setupConnections()
{
    connect(m_startStopButton, &QPushButton::clicked, this, &MainWindow::onStartStopClicked);
    connect(m_readDataButton, &QPushButton::clicked, this, &MainWindow::onReadDataClicked);
    connect(m_clearButton, &QPushButton::clicked, this, &MainWindow::onClearClicked);
    connect(&m_controller, &AsyncController::dataReceived, this, &MainWindow::onDataReceived);
    connect(&m_controller, &AsyncController::errorOccurred, this, &MainWindow::onErrorOccurred);
    connect(m_statsTimer, &QTimer::timeout, this, &MainWindow::updateStatistics);
}

void MainWindow::onStartStopClicked()
{
    if (m_controller.lastError() == AsyncController::BufferOverflow) {
        m_controller.clearBuffer();
    }

    if (m_startStopButton->text() == "Запуск устройства") {
        m_controller.startDeviceSimulation();
        m_startStopButton->setText("Остановка устройства");
        m_statusLabel->setText("Статус: Запущено");
    } else {
        m_controller.stopDeviceSimulation();
        m_startStopButton->setText("Запуск устройства");
        m_statusLabel->setText("Статус: Остановлено");
    }
}

void MainWindow::onReadDataClicked()
{
    // Синхронное чтение доступных данных
    QByteArray data = m_controller.readData();

    if (!data.isEmpty()) {
        QString hexData = data.toHex(' ').toUpper();
        m_dataDisplay->append(QString("Прочитано %1 байт: %2")
                             .arg(data.size())
                             .arg(hexData.left(100) + (hexData.length() > 100 ? "..." : "")));
    } else {
        m_dataDisplay->append("Нет данных для чтения или таймаут");
    }
}

void MainWindow::onClearClicked()
{
    m_controller.clearBuffer();
    m_dataDisplay->clear();
    m_totalPackets = 0;
    m_throughputHistory.clear();
    m_packetSizeHistory.clear();
    m_bufferSizeHistory.clear();
    m_throughputSeries->clear();
    m_packetSizeSeries->clear();
    m_bufferSizeSeries->clear();
    updateStatistics();
}

void MainWindow::onDataReceived(int size)
{
    m_totalPackets++;
    m_packetSizeHistory.append(size);

    // Ограничиваем историю для графиков
    if (m_packetSizeHistory.size() > 50) {
        m_packetSizeHistory.removeFirst();
    }
}

void MainWindow::onErrorOccurred(AsyncController::ErrorCode error)
{
    QString errorMsg;
    switch (error) {
    case AsyncController::TimeoutError:
        errorMsg = "Таймаут чтения данных";
        break;
    case AsyncController::BufferOverflow:
        errorMsg = "Переполнение буфера";
        break;
    case AsyncController::DeviceError:
        errorMsg = "Ошибка устройства";
        break;
    default:
        errorMsg = "Неизвестная ошибка";
    }

    m_dataDisplay->append("ОШИБКА: " + errorMsg);
    m_statusLabel->setText("Статус: Ошибка - " + errorMsg);
}

void MainWindow::updateStatistics()
{
    int available = m_controller.bytesAvailable();
    m_statsLabel->setText(QString("Статистика: %1 пакетов, %2 байт в буфере")
                         .arg(m_totalPackets)
                         .arg(available));

    updateCharts(available); // Передаем available как параметр
}

void MainWindow::updateCharts(int availableBytes)
{
    // График 1: Пропускная способность (байт/сек)
    m_throughputSeries->clear();
    double totalThroughput = 0;
    for (int i = 0; i < m_throughputHistory.size(); ++i) {
        m_throughputSeries->append(i, m_throughputHistory[i]);
        totalThroughput += m_throughputHistory[i];
    }

    if (!m_throughputHistory.isEmpty()) {
        double avgThroughput = totalThroughput / m_throughputHistory.size();
        m_throughputSeries->chart()->setTitle(
            QString("Пропускная способность (Средняя: %1 байт/сек)").arg(avgThroughput, 0, 'f', 1));
    }

    // График 2: Размер последних пакетов
    m_packetSizeSeries->clear();
    for (int i = 0; i < m_packetSizeHistory.size(); ++i) {
        m_packetSizeSeries->append(i, m_packetSizeHistory[i]);
    }

    // График 3: Размер буфера во времени
    m_bufferSizeHistory.append(availableBytes);
    if (m_bufferSizeHistory.size() > 60) {
        m_bufferSizeHistory.removeFirst();
    }

    m_bufferSizeSeries->clear();
    for (int i = 0; i < m_bufferSizeHistory.size(); ++i) {
        m_bufferSizeSeries->append(i, m_bufferSizeHistory[i]);
    }

    // Обновляем пропускную способность для следующей секунды
    m_throughputHistory.append(availableBytes);
    if (m_throughputHistory.size() > 60) {
        m_throughputHistory.removeFirst();
    }
}
