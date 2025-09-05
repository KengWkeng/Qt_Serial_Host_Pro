#ifndef DATAFRAMEPARSER_H
#define DATAFRAMEPARSER_H

#include <QObject>
#include <QByteArray>
#include <QMap>
#include <QQueue>
#include <QMutex>
#include <QThread>
#include "jsonconfigparser.h"

/**
 * @brief 解析后的数据字段
 */
struct ParsedDataField {
    QString name;           // 字段名称
    QList<int> rawValues;   // 原始字节值
    double convertedValue;  // 转换后的浮点值
    QString unit;           // 单位（可选）
};

/**
 * @brief 数据帧解析类
 * 负责接收数据的缓冲、帧同步、字段解析和数值转换
 * 运行在独立线程中，通过信号与主线程通信
 */
class DataFrameParser : public QObject
{
    Q_OBJECT

public:
    explicit DataFrameParser(QObject *parent = nullptr);
    ~DataFrameParser();

    // 配置设置
    void setConfig(JsonConfigParser *config);
    
    // 数据处理
    void processReceivedData(const QByteArray &data);
    void clearBuffer();
    
    // 统计信息
    int getValidFrameCount() const;
    int getInvalidFrameCount() const;
    void resetStatistics();

signals:
    // 解析结果信号
    void framesParsed(const QList<ParsedDataField> &fields);
    void parsingError(const QString &error);
    
    // 统计信息信号
    void statisticsUpdated(int validFrames, int invalidFrames);

private slots:
    void processBuffer();

private:
    JsonConfigParser *m_config;        // 配置解析器
    QByteArray m_buffer;               // 接收数据缓冲区
    QList<FrameField> m_receiveFields; // 接收帧字段配置
    
    // 统计信息
    int m_validFrameCount;             // 有效帧计数
    int m_invalidFrameCount;           // 无效帧计数
    
    // 线程安全
    mutable QMutex m_mutex;
    
    // 私有方法
    bool findFrameStart(int &startIndex);
    bool extractFrame(int startIndex, QByteArray &frame);
    bool validateFrame(const QByteArray &frame);
    QList<ParsedDataField> parseFrame(const QByteArray &frame);
    
    // 数值转换方法
    double convertRawValue(const QList<int> &rawBytes, double a, double b, const QString &endian);
    quint64 bytesToInteger(const QList<int> &bytes, const QString &endian);
    
    // 帧同步方法
    QList<int> getHeaderBytes();
    QList<int> getTailBytes();
    int getExpectedFrameLength();
    
    // 调试方法
    void debugFrame(const QByteArray &frame, const QString &status);
};

#endif // DATAFRAMEPARSER_H
