#ifndef JSONCONFIGPARSER_H
#define JSONCONFIGPARSER_H

#include <QObject>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonValue>
#include <QString>
#include <QStringList>

/**
 * @brief 数据帧字段结构
 */
struct FrameField {
    QString type;           // 字段类型: "header", "data", "tail"
    QString name;           // 字段名称（仅data类型有效）
    int bytes;              // 字节数（仅data类型有效）
    QList<int> values;      // 固定值（header和tail类型）
    QList<int> defaultValue; // 默认值（data类型发送时使用）
    double a;               // 线性转换系数a（接收时使用）
    double b;               // 线性转换系数b（接收时使用）
    QString endian;         // 字节序："big"或"little"（接收时使用）
};

/**
 * @brief JSON配置解析类
 * 负责解析config.json配置文件，提供帧格式定义和配置参数
 */
class JsonConfigParser : public QObject
{
    Q_OBJECT

public:
    explicit JsonConfigParser(QObject *parent = nullptr);
    ~JsonConfigParser();

    // 配置文件加载
    bool loadConfig(const QString &filePath);
    bool reloadConfig();
    QString getLastError() const;
    
    // 发送帧配置
    QList<FrameField> getSendFrameFields() const;
    QByteArray assembleSendFrame(const QMap<QString, QList<int>> &dataFields) const;
    int getSendFrameLength() const;
    
    // 接收帧配置
    QList<FrameField> getReceiveFrameFields() const;
    QStringList getReceiveDataFieldNames() const;
    int getReceiveFrameLength() const;
    
    // 绘图配置
    QStringList getPlotFields() const;
    
    // 串口配置
    int getBaudRate() const;
    int getDataBits() const;
    int getStopBits() const;
    QString getParity() const;
    QString getFlowControl() const;
    
    // 绘图参数配置
    int getMaxPlotPoints() const;
    int getPlotUpdateInterval() const;
    bool isAutoScale() const;
    
    // 配置验证
    bool isConfigValid() const;
    QStringList getValidationErrors() const;

signals:
    void configLoaded();
    void configError(const QString &error);

private:
    QString m_configFilePath;           // 配置文件路径
    QJsonDocument m_jsonDocument;       // JSON文档对象
    QJsonObject m_rootObject;           // 根JSON对象
    QString m_lastError;                // 最后的错误信息
    
    QList<FrameField> m_sendFields;     // 发送帧字段列表
    QList<FrameField> m_receiveFields;  // 接收帧字段列表
    QStringList m_plotFields;           // 绘图字段列表
    
    // 私有解析方法
    bool parseJsonDocument();
    bool parseSendFields();
    bool parseReceiveFields();
    bool parsePlotFields();
    bool parseSerialConfig();
    bool parsePlotConfig();
    
    FrameField parseFrameField(const QJsonObject &fieldObject, bool isReceive = false);
    bool validateFrameField(const FrameField &field, bool isReceive = false);
    
    // 工具方法
    QList<int> jsonArrayToIntList(const QJsonArray &array);
    QString endianToString(const QJsonValue &value);
    
    // 验证方法
    bool validateConfig();
    void addValidationError(const QString &error);
    QStringList m_validationErrors;
};

#endif // JSONCONFIGPARSER_H
