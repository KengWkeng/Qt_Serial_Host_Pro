#include "dataframeparser.h"
#include <QDebug>
#include <QtEndian>

DataFrameParser::DataFrameParser(QObject *parent)
    : QObject(parent)
    , m_config(nullptr)
    , m_validFrameCount(0)
    , m_invalidFrameCount(0)
{
    qDebug() << "数据帧解析器初始化完成";
}

DataFrameParser::~DataFrameParser()
{
    qDebug() << "数据帧解析器已销毁";
}

void DataFrameParser::setConfig(JsonConfigParser *config)
{
    QMutexLocker locker(&m_mutex);
    m_config = config;
    if (m_config) {
        m_receiveFields = m_config->getReceiveFrameFields();
        qDebug() << "数据帧解析器配置已更新，接收字段数:" << m_receiveFields.size();
    }
}

void DataFrameParser::processReceivedData(const QByteArray &data)
{
    QMutexLocker locker(&m_mutex);
    
    if (!m_config || m_receiveFields.isEmpty()) {
        emit parsingError("解析器配置未设置或接收字段为空");
        return;
    }
    
    // 将新数据添加到缓冲区
    m_buffer.append(data);
    qDebug() << "接收到" << data.size() << "字节数据，缓冲区总大小:" << m_buffer.size();
    
    // 处理缓冲区中的数据
    processBuffer();
}

void DataFrameParser::clearBuffer()
{
    QMutexLocker locker(&m_mutex);
    m_buffer.clear();
    qDebug() << "数据缓冲区已清空";
}

int DataFrameParser::getValidFrameCount() const
{
    QMutexLocker locker(&m_mutex);
    return m_validFrameCount;
}

int DataFrameParser::getInvalidFrameCount() const
{
    QMutexLocker locker(&m_mutex);
    return m_invalidFrameCount;
}

void DataFrameParser::resetStatistics()
{
    QMutexLocker locker(&m_mutex);
    m_validFrameCount = 0;
    m_invalidFrameCount = 0;
    emit statisticsUpdated(m_validFrameCount, m_invalidFrameCount);
    qDebug() << "解析统计信息已重置";
}

void DataFrameParser::processBuffer()
{
    int expectedFrameLength = getExpectedFrameLength();
    if (expectedFrameLength <= 0) {
        emit parsingError("无法确定期望的帧长度");
        return;
    }
    
    while (m_buffer.size() >= expectedFrameLength) {
        int startIndex = -1;
        
        // 查找帧起始位置
        if (!findFrameStart(startIndex)) {
            // 没有找到帧头，清除部分缓冲区数据
            if (m_buffer.size() > expectedFrameLength * 2) {
                m_buffer.remove(0, m_buffer.size() - expectedFrameLength + 1);
                qDebug() << "未找到帧头，清理缓冲区";
            }
            break;
        }
        
        // 提取完整帧
        QByteArray frame;
        if (!extractFrame(startIndex, frame)) {
            // 数据不足，等待更多数据
            break;
        }
        
        // 验证和解析帧
        if (validateFrame(frame)) {
            QList<ParsedDataField> parsedFields = parseFrame(frame);
            if (!parsedFields.isEmpty()) {
                m_validFrameCount++;
                emit framesParsed(parsedFields);
                debugFrame(frame, "解析成功");
            } else {
                m_invalidFrameCount++;
                debugFrame(frame, "解析失败");
            }
        } else {
            m_invalidFrameCount++;
            debugFrame(frame, "验证失败");
        }
        
        // 移除已处理的数据
        m_buffer.remove(0, startIndex + expectedFrameLength);
        
        // 更新统计信息
        emit statisticsUpdated(m_validFrameCount, m_invalidFrameCount);
    }
}

bool DataFrameParser::findFrameStart(int &startIndex)
{
    QList<int> headerBytes = getHeaderBytes();
    if (headerBytes.isEmpty()) {
        startIndex = 0;
        return true;
    }
    
    for (int i = 0; i <= m_buffer.size() - headerBytes.size(); ++i) {
        bool found = true;
        for (int j = 0; j < headerBytes.size(); ++j) {
            if (static_cast<unsigned char>(m_buffer[i + j]) != headerBytes[j]) {
                found = false;
                break;
            }
        }
        if (found) {
            startIndex = i;
            return true;
        }
    }
    
    return false;
}

bool DataFrameParser::extractFrame(int startIndex, QByteArray &frame)
{
    int expectedLength = getExpectedFrameLength();
    if (startIndex + expectedLength > m_buffer.size()) {
        return false;
    }
    
    frame = m_buffer.mid(startIndex, expectedLength);
    return true;
}

bool DataFrameParser::validateFrame(const QByteArray &frame)
{
    if (frame.size() != getExpectedFrameLength()) {
        return false;
    }
    
    // 验证帧头
    QList<int> headerBytes = getHeaderBytes();
    if (!headerBytes.isEmpty()) {
        for (int i = 0; i < headerBytes.size(); ++i) {
            if (static_cast<unsigned char>(frame[i]) != headerBytes[i]) {
                return false;
            }
        }
    }
    
    // 验证帧尾
    QList<int> tailBytes = getTailBytes();
    if (!tailBytes.isEmpty()) {
        int tailStart = frame.size() - tailBytes.size();
        for (int i = 0; i < tailBytes.size(); ++i) {
            if (static_cast<unsigned char>(frame[tailStart + i]) != tailBytes[i]) {
                return false;
            }
        }
    }
    
    return true;
}

QList<ParsedDataField> DataFrameParser::parseFrame(const QByteArray &frame)
{
    QList<ParsedDataField> parsedFields;
    int currentIndex = 0;
    
    for (const FrameField &field : m_receiveFields) {
        if (field.type == "header" || field.type == "tail") {
            // 跳过固定字段
            currentIndex += field.values.size();
        } else if (field.type == "data") {
            // 解析数据字段
            ParsedDataField parsedField;
            parsedField.name = field.name;
            
            // 提取原始字节值
            for (int i = 0; i < field.bytes; ++i) {
                if (currentIndex + i < frame.size()) {
                    parsedField.rawValues.append(static_cast<unsigned char>(frame[currentIndex + i]));
                }
            }
            
            // 进行线性转换
            parsedField.convertedValue = convertRawValue(parsedField.rawValues, field.a, field.b, field.endian);
            
            parsedFields.append(parsedField);
            currentIndex += field.bytes;
        }
    }
    
    return parsedFields;
}

double DataFrameParser::convertRawValue(const QList<int> &rawBytes, double a, double b, const QString &endian)
{
    if (rawBytes.isEmpty()) {
        return 0.0;
    }

    // 将字节转换为整数
    quint64 intValue = bytesToInteger(rawBytes, endian);

    // 应用线性转换: y = a*x + b
    double result = a * static_cast<double>(intValue) + b;

    // 保留两位小数
    return qRound(result * 100.0) / 100.0;
}

quint64 DataFrameParser::bytesToInteger(const QList<int> &bytes, const QString &endian)
{
    quint64 result = 0;

    if (endian.toLower() == "big") {
        // 大端字节序
        for (int i = 0; i < bytes.size(); ++i) {
            result = (result << 8) | static_cast<quint8>(bytes[i]);
        }
    } else {
        // 小端字节序
        for (int i = bytes.size() - 1; i >= 0; --i) {
            result = (result << 8) | static_cast<quint8>(bytes[i]);
        }
    }

    return result;
}

QList<int> DataFrameParser::getHeaderBytes()
{
    for (const FrameField &field : m_receiveFields) {
        if (field.type == "header") {
            return field.values;
        }
    }
    return QList<int>();
}

QList<int> DataFrameParser::getTailBytes()
{
    for (const FrameField &field : m_receiveFields) {
        if (field.type == "tail") {
            return field.values;
        }
    }
    return QList<int>();
}

int DataFrameParser::getExpectedFrameLength()
{
    int length = 0;
    for (const FrameField &field : m_receiveFields) {
        if (field.type == "header" || field.type == "tail") {
            length += field.values.size();
        } else if (field.type == "data") {
            length += field.bytes;
        }
    }
    return length;
}

void DataFrameParser::debugFrame(const QByteArray &frame, const QString &status)
{
    qDebug() << QString("帧%1: %2 (长度: %3)")
                .arg(status)
                .arg(QString(frame.toHex(' ').toUpper()))
                .arg(frame.size());
}
