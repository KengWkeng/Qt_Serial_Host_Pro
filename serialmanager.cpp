#include "serialmanager.h"
#include <QDebug>

SerialManager::SerialManager(QObject *parent)
    : QObject(parent)
    , m_serialPort(new QSerialPort(this))
    , m_periodicTimer(new QTimer(this))
    , m_totalBytesReceived(0)
    , m_totalBytesSent(0)
{
    // 连接串口信号
    connect(m_serialPort, &QSerialPort::readyRead, this, &SerialManager::handleReadyRead);
    connect(m_serialPort, &QSerialPort::errorOccurred, this, &SerialManager::handleError);
    
    // 连接定时器信号
    connect(m_periodicTimer, &QTimer::timeout, this, &SerialManager::sendPeriodicData);
    
    qDebug() << "串口管理器初始化完成";
}

SerialManager::~SerialManager()
{
    closePort();
    qDebug() << "串口管理器已销毁";
}

QStringList SerialManager::getAvailablePorts()
{
    QStringList portList;
    const auto infos = QSerialPortInfo::availablePorts();
    
    for (const QSerialPortInfo &info : infos) {
        QString portDescription = QString("%1 (%2)")
                                    .arg(info.portName())
                                    .arg(info.description());
        portList << portDescription;
    }
    
    qDebug() << "枚举到" << portList.size() << "个串口设备:" << portList;
    return portList;
}

bool SerialManager::openPort(const QString &portName, qint32 baudRate,
                            QSerialPort::DataBits dataBits, QSerialPort::Parity parity,
                            QSerialPort::StopBits stopBits, QSerialPort::FlowControl flowControl)
{
    QMutexLocker locker(&m_mutex);
    
    if (m_serialPort->isOpen()) {
        closePort();
    }
    
    // 提取端口名称（去掉描述部分）
    QString actualPortName = portName.split(" ").first();
    
    m_serialPort->setPortName(actualPortName);
    m_serialPort->setBaudRate(baudRate);
    m_serialPort->setDataBits(dataBits);
    m_serialPort->setParity(parity);
    m_serialPort->setStopBits(stopBits);
    m_serialPort->setFlowControl(flowControl);
    
    if (m_serialPort->open(QIODevice::ReadWrite)) {
        resetStatistics();
        emit connectionStatusChanged(true);
        qDebug() << "串口连接成功:" << actualPortName 
                 << "波特率:" << baudRate;
        return true;
    } else {
        QString error = QString("串口连接失败: %1 - %2")
                          .arg(actualPortName)
                          .arg(m_serialPort->errorString());
        emit connectionError(error);
        qDebug() << error;
        return false;
    }
}

void SerialManager::closePort()
{
    QMutexLocker locker(&m_mutex);
    
    stopPeriodicSend();
    
    if (m_serialPort->isOpen()) {
        m_serialPort->close();
        emit connectionStatusChanged(false);
        qDebug() << "串口已断开连接";
    }
}

bool SerialManager::isConnected() const
{
    QMutexLocker locker(&m_mutex);
    return m_serialPort->isOpen();
}

void SerialManager::sendData(const QByteArray &data)
{
    QMutexLocker locker(&m_mutex);
    
    if (!m_serialPort->isOpen()) {
        emit sendError("串口未连接，无法发送数据");
        return;
    }
    
    qint64 bytesWritten = m_serialPort->write(data);
    if (bytesWritten == -1) {
        emit sendError("数据发送失败: " + m_serialPort->errorString());
    } else {
        m_totalBytesSent += bytesWritten;
        emit dataSent(data);
        emit bytesSent(m_totalBytesSent);
        qDebug() << "发送数据:" << data.toHex(' ').toUpper() 
                 << "字节数:" << bytesWritten;
    }
}

void SerialManager::startPeriodicSend(const QByteArray &data, int intervalMs)
{
    m_periodicData = data;
    m_periodicTimer->start(intervalMs);
    qDebug() << "开始定时发送，间隔:" << intervalMs << "ms";
}

void SerialManager::stopPeriodicSend()
{
    m_periodicTimer->stop();
    qDebug() << "停止定时发送";
}

QString SerialManager::getCurrentPortName() const
{
    QMutexLocker locker(&m_mutex);
    return m_serialPort->portName();
}

QString SerialManager::getPortDescription() const
{
    QMutexLocker locker(&m_mutex);
    QSerialPortInfo info(m_serialPort->portName());
    return info.description();
}

void SerialManager::handleReadyRead()
{
    QByteArray data = m_serialPort->readAll();
    if (!data.isEmpty()) {
        m_totalBytesReceived += data.size();
        emit dataReceived(data);
        emit bytesReceived(m_totalBytesReceived);
        qDebug() << "接收数据:" << data.toHex(' ').toUpper() 
                 << "字节数:" << data.size();
    }
}

void SerialManager::handleError(QSerialPort::SerialPortError error)
{
    if (error != QSerialPort::NoError) {
        QString errorString = QString("串口错误: %1").arg(m_serialPort->errorString());
        emit connectionError(errorString);
        qDebug() << errorString;
    }
}

void SerialManager::sendPeriodicData()
{
    if (!m_periodicData.isEmpty()) {
        sendData(m_periodicData);
    }
}

void SerialManager::resetStatistics()
{
    m_totalBytesReceived = 0;
    m_totalBytesSent = 0;
}

void SerialManager::emitStatistics()
{
    emit bytesReceived(m_totalBytesReceived);
    emit bytesSent(m_totalBytesSent);
}
