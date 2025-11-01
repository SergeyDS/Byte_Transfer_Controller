#include "async_controller.h"
#include <QtMath>
#include <QDebug>
#include <QRandomGenerator>

AsyncController::AsyncController(QObject *parent)
    : QObject(parent)
    , m_simulationTimer(new QTimer(this))
    , m_lastError(NoError)
    , m_deviceActive(false)
    , m_totalBytesReceived(0)
{
    m_simulationTimer->setSingleShot(false);
    connect(m_simulationTimer, &QTimer::timeout, this, &AsyncController::simulateDeviceData);
}

AsyncController::~AsyncController()
{
    stopDeviceSimulation();
}

// Асинхронный ввод - быстрый, без долгих блокировок
void AsyncController::onAsyncDataReceived(const QByteArray &data)
{
    if (data.isEmpty()) {
        return;
    }

    // Быстрая блокировка только для добавления данных
    {
        QMutexLocker locker(&m_mutex);

        // Проверка переполнения буфера
        if (m_buffer.size() > 1000) { // Максимум 1000 пакетов в буфере
            m_lastError = BufferOverflow;
            emit errorOccurred(BufferOverflow);
            return;
        }

        m_buffer.enqueue(data);
        m_totalBytesReceived += data.size();
    }

    // Сигнализируем о новых данных (вне блокировки)
    m_dataAvailable.wakeAll();
    emit dataReceived(data.size());

    qDebug() << "Async data received:" << data.size() << "bytes, total:" << m_totalBytesReceived;
}

// Синхронное чтение данных
QByteArray AsyncController::readData(int maxSize, int timeoutMs)
{
    QMutexLocker locker(&m_mutex);

    // Ждем данных с таймаутом
    if (m_buffer.isEmpty() && !m_dataAvailable.wait(&m_mutex, timeoutMs)) {
        m_lastError = TimeoutError;
        emit errorOccurred(TimeoutError);
        return QByteArray();
    }

    if (m_buffer.isEmpty()) {
        return QByteArray();
    }

    QByteArray result;
    if (maxSize <= 0) {
        // Читаем все доступные данные
        while (!m_buffer.isEmpty()) {
            result.append(m_buffer.dequeue());
        }
    } else {
        // Читаем до maxSize байт
        while (!m_buffer.isEmpty() && result.size() < maxSize) {
            QByteArray chunk = m_buffer.dequeue();
            if (result.size() + chunk.size() <= maxSize) {
                result.append(chunk);
            } else {
                // Частичное чтение пакета
                int remaining = maxSize - result.size();
                result.append(chunk.left(remaining));
                // Возвращаем остаток в буфер
                m_buffer.prepend(chunk.mid(remaining));
                break;
            }
        }
    }

    m_lastError = NoError;
    return result;
}

// Чтение точного размера данных
QByteArray AsyncController::readExactSize(int size, int timeoutMs)
{
    QByteArray result;
    QElapsedTimer timer;
    timer.start();

    while (result.size() < size && timer.elapsed() < timeoutMs) {
        QByteArray chunk = readData(size - result.size(),
                                  timeoutMs - timer.elapsed());
        if (chunk.isEmpty()) {
            break;
        }
        result.append(chunk);
    }

    if (result.size() != size) {
        m_lastError = TimeoutError;
    }

    return result;
}

int AsyncController::bytesAvailable() const
{
    QMutexLocker locker(&m_mutex);
    int total = 0;
    for (const QByteArray &chunk : m_buffer) {
        total += chunk.size();
    }
    return total;
}

void AsyncController::clearBuffer()
{
    QMutexLocker locker(&m_mutex);
    m_buffer.clear();
    m_lastError = NoError;
}

void AsyncController::startDeviceSimulation()
{
    if (m_deviceActive) return;

    m_deviceActive = true;
    m_simulationTimer->start(100); // Генерация данных каждые 100мс
    qDebug() << "Device simulation started";
}

void AsyncController::stopDeviceSimulation()
{
    m_deviceActive = false;
    m_simulationTimer->stop();
    qDebug() << "Device simulation stopped";
}

void AsyncController::simulateDeviceData()
{
    if (!m_deviceActive) return;

    // Генерация случайных данных разного размера (современный способ)
    int size = QRandomGenerator::global()->bounded(10, 110); // 10-109 байт
    QByteArray data;
    data.resize(size);

    for (int i = 0; i < size; ++i) {
        data[i] = QRandomGenerator::global()->bounded(256); // 0-255
    }

    // Имитация асинхронного получения данных
    onAsyncDataReceived(data);
}
