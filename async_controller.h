#ifndef ASYNC_CONTROLLER_H
#define ASYNC_CONTROLLER_H

#include <QObject>
#include <QByteArray>
#include <QQueue>
#include <QMutex>
#include <QWaitCondition>
#include <QTimer>
#include <QDebug>

class AsyncController : public QObject
{
    Q_OBJECT

public:
    enum ErrorCode {
        NoError = 0,
        TimeoutError,
        BufferOverflow,
        DeviceError
    };

    explicit AsyncController(QObject *parent = nullptr);
    ~AsyncController();

    // Синхронное API для клиента
    QByteArray readData(int maxSize = -1, int timeoutMs = 5000);
    QByteArray readExactSize(int size, int timeoutMs = 5000);
    int bytesAvailable() const;
    void clearBuffer();
    ErrorCode lastError() const { return m_lastError; }

    // Управление устройством
    void startDeviceSimulation();
    void stopDeviceSimulation();

signals:
    void dataReceived(int size);
    void errorOccurred(ErrorCode error);

public slots:
    // Асинхронный ввод (вызывается из прерывания/callback)
    void onAsyncDataReceived(const QByteArray &data);

private slots:
    void simulateDeviceData();

private:
    QQueue<QByteArray> m_buffer;
    mutable QMutex m_mutex;
    QWaitCondition m_dataAvailable;

    QTimer *m_simulationTimer;
    ErrorCode m_lastError;
    bool m_deviceActive;
    int m_totalBytesReceived;
};

#endif // ASYNC_CONTROLLER_H
