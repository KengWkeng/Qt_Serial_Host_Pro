#ifndef SERIALMANAGER_H
#define SERIALMANAGER_H

#include <QObject>
#include <QSerialPort>
#include <QSerialPortInfo>
#include <QTimer>
#include <QThread>
#include <QMutex>
#include <QQueue>

/**
 * @brief 串口管理类
 * 负责串口设备的枚举、连接管理、数据收发
 * 使用多线程架构，避免阻塞主UI线程
 */
class SerialManager : public QObject
{
    Q_OBJECT

public:
    explicit SerialManager(QObject *parent = nullptr);
    ~SerialManager();

    // 串口设备枚举
    QStringList getAvailablePorts();
    
    // 串口连接管理
    bool openPort(const QString &portName, qint32 baudRate = 9600, 
                  QSerialPort::DataBits dataBits = QSerialPort::Data8,
                  QSerialPort::Parity parity = QSerialPort::NoParity,
                  QSerialPort::StopBits stopBits = QSerialPort::OneStop,
                  QSerialPort::FlowControl flowControl = QSerialPort::NoFlowControl);
    void closePort();
    bool isConnected() const;
    
    // 数据发送
    void sendData(const QByteArray &data);
    void startPeriodicSend(const QByteArray &data, int intervalMs);
    void stopPeriodicSend();
    
    // 获取串口信息
    QString getCurrentPortName() const;
    QString getPortDescription() const;
    
signals:
    // 连接状态信号
    void connectionStatusChanged(bool connected);
    void connectionError(const QString &error);
    
    // 数据接收信号
    void dataReceived(const QByteArray &data);
    
    // 数据发送信号
    void dataSent(const QByteArray &data);
    void sendError(const QString &error);
    
    // 统计信息信号
    void bytesReceived(qint64 bytes);
    void bytesSent(qint64 bytes);

private slots:
    void handleReadyRead();
    void handleError(QSerialPort::SerialPortError error);
    void sendPeriodicData();

private:
    QSerialPort *m_serialPort;          // 串口对象
    QTimer *m_periodicTimer;            // 定时发送定时器
    QByteArray m_periodicData;          // 定时发送的数据
    
    // 统计信息
    qint64 m_totalBytesReceived;        // 总接收字节数
    qint64 m_totalBytesSent;            // 总发送字节数
    
    // 线程安全
    mutable QMutex m_mutex;
    
    // 私有方法
    void resetStatistics();
    void emitStatistics();
};

#endif // SERIALMANAGER_H
