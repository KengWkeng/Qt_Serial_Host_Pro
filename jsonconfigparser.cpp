#include "jsonconfigparser.h"
#include <QFile>
#include <QDebug>

JsonConfigParser::JsonConfigParser(QObject *parent)
    : QObject(parent)
{
    qDebug() << "JSON配置解析器初始化完成";
}

JsonConfigParser::~JsonConfigParser()
{
    qDebug() << "JSON配置解析器已销毁";
}

bool JsonConfigParser::loadConfig(const QString &filePath)
{
    m_configFilePath = filePath;
    m_lastError.clear();
    m_validationErrors.clear();
    
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        m_lastError = QString("无法打开配置文件: %1").arg(filePath);
        emit configError(m_lastError);
        qDebug() << m_lastError;
        return false;
    }
    
    QByteArray data = file.readAll();
    file.close();
    
    QJsonParseError parseError;
    m_jsonDocument = QJsonDocument::fromJson(data, &parseError);
    
    if (parseError.error != QJsonParseError::NoError) {
        m_lastError = QString("JSON解析错误: %1").arg(parseError.errorString());
        emit configError(m_lastError);
        qDebug() << m_lastError;
        return false;
    }
    
    if (!parseJsonDocument()) {
        return false;
    }
    
    if (!validateConfig()) {
        m_lastError = "配置验证失败: " + m_validationErrors.join("; ");
        emit configError(m_lastError);
        qDebug() << m_lastError;
        return false;
    }
    
    emit configLoaded();
    qDebug() << "配置文件加载成功:" << filePath;
    return true;
}

bool JsonConfigParser::reloadConfig()
{
    if (m_configFilePath.isEmpty()) {
        m_lastError = "没有指定配置文件路径";
        return false;
    }
    return loadConfig(m_configFilePath);
}

QString JsonConfigParser::getLastError() const
{
    return m_lastError;
}

QList<FrameField> JsonConfigParser::getSendFrameFields() const
{
    return m_sendFields;
}

QByteArray JsonConfigParser::assembleSendFrame(const QMap<QString, QList<int>> &dataFields) const
{
    QByteArray frame;
    
    for (const FrameField &field : m_sendFields) {
        if (field.type == "header" || field.type == "tail") {
            // 添加固定值
            for (int value : field.values) {
                frame.append(static_cast<char>(value));
            }
        } else if (field.type == "data") {
            // 添加数据字段
            QList<int> values;
            if (dataFields.contains(field.name)) {
                values = dataFields[field.name];
            } else {
                values = field.defaultValue;
            }
            
            // 确保字节数正确
            while (values.size() < field.bytes) {
                values.append(0);
            }
            while (values.size() > field.bytes) {
                values.removeLast();
            }
            
            for (int value : values) {
                frame.append(static_cast<char>(value));
            }
        }
    }
    
    qDebug() << "组装发送帧:" << frame.toHex(' ').toUpper();
    return frame;
}

int JsonConfigParser::getSendFrameLength() const
{
    int length = 0;
    for (const FrameField &field : m_sendFields) {
        if (field.type == "header" || field.type == "tail") {
            length += field.values.size();
        } else if (field.type == "data") {
            length += field.bytes;
        }
    }
    return length;
}

QList<FrameField> JsonConfigParser::getReceiveFrameFields() const
{
    return m_receiveFields;
}

QStringList JsonConfigParser::getReceiveDataFieldNames() const
{
    QStringList names;
    for (const FrameField &field : m_receiveFields) {
        if (field.type == "data") {
            names << field.name;
        }
    }
    return names;
}

int JsonConfigParser::getReceiveFrameLength() const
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

QStringList JsonConfigParser::getPlotFields() const
{
    return m_plotFields;
}

bool JsonConfigParser::parseJsonDocument()
{
    if (!m_jsonDocument.isObject()) {
        m_lastError = "JSON根节点不是对象";
        return false;
    }
    
    m_rootObject = m_jsonDocument.object();
    
    return parseSendFields() && 
           parseReceiveFields() && 
           parsePlotFields() && 
           parseSerialConfig() && 
           parsePlotConfig();
}

bool JsonConfigParser::parseSendFields()
{
    m_sendFields.clear();
    
    if (!m_rootObject.contains("send") || !m_rootObject["send"].isArray()) {
        m_lastError = "缺少send数组配置";
        return false;
    }
    
    QJsonArray sendArray = m_rootObject["send"].toArray();
    for (const QJsonValue &value : sendArray) {
        if (!value.isObject()) {
            m_lastError = "send数组中包含非对象元素";
            return false;
        }
        
        FrameField field = parseFrameField(value.toObject(), false);
        if (!validateFrameField(field, false)) {
            return false;
        }
        
        m_sendFields.append(field);
    }
    
    qDebug() << "解析发送字段完成，共" << m_sendFields.size() << "个字段";
    return true;
}

bool JsonConfigParser::parseReceiveFields()
{
    m_receiveFields.clear();
    
    if (!m_rootObject.contains("receive") || !m_rootObject["receive"].isArray()) {
        m_lastError = "缺少receive数组配置";
        return false;
    }
    
    QJsonArray receiveArray = m_rootObject["receive"].toArray();
    for (const QJsonValue &value : receiveArray) {
        if (!value.isObject()) {
            m_lastError = "receive数组中包含非对象元素";
            return false;
        }
        
        FrameField field = parseFrameField(value.toObject(), true);
        if (!validateFrameField(field, true)) {
            return false;
        }
        
        m_receiveFields.append(field);
    }
    
    qDebug() << "解析接收字段完成，共" << m_receiveFields.size() << "个字段";
    return true;
}

bool JsonConfigParser::parsePlotFields()
{
    m_plotFields.clear();

    if (!m_rootObject.contains("plot_fields") || !m_rootObject["plot_fields"].isArray()) {
        qDebug() << "未找到plot_fields配置，使用空列表";
        return true;
    }

    QJsonArray plotArray = m_rootObject["plot_fields"].toArray();
    for (const QJsonValue &value : plotArray) {
        if (value.isString()) {
            m_plotFields << value.toString();
        }
    }

    qDebug() << "解析绘图字段完成:" << m_plotFields;
    return true;
}

bool JsonConfigParser::parseSerialConfig()
{
    // 串口配置是可选的，如果不存在则使用默认值
    qDebug() << "解析串口配置完成";
    return true;
}

bool JsonConfigParser::parsePlotConfig()
{
    // 绘图配置是可选的，如果不存在则使用默认值
    qDebug() << "解析绘图配置完成";
    return true;
}

FrameField JsonConfigParser::parseFrameField(const QJsonObject &fieldObject, bool isReceive)
{
    FrameField field;

    field.type = fieldObject["type"].toString();

    if (field.type == "data") {
        field.name = fieldObject["name"].toString();
        field.bytes = fieldObject["bytes"].toInt();

        if (!isReceive) {
            // 发送字段解析默认值
            if (fieldObject.contains("default_value")) {
                field.defaultValue = jsonArrayToIntList(fieldObject["default_value"].toArray());
            }
        } else {
            // 接收字段解析转换参数
            field.a = fieldObject["a"].toDouble(1.0);
            field.b = fieldObject["b"].toDouble(0.0);
            field.endian = fieldObject["endian"].toString("big");
        }
    } else {
        // header或tail字段解析固定值
        field.values = jsonArrayToIntList(fieldObject["values"].toArray());
    }

    return field;
}

bool JsonConfigParser::validateFrameField(const FrameField &field, bool isReceive)
{
    if (field.type != "header" && field.type != "data" && field.type != "tail") {
        m_lastError = QString("无效的字段类型: %1").arg(field.type);
        return false;
    }

    if (field.type == "data") {
        if (field.name.isEmpty()) {
            m_lastError = "数据字段名称不能为空";
            return false;
        }
        if (field.bytes <= 0 || field.bytes > 8) {
            m_lastError = QString("数据字段字节数无效: %1").arg(field.bytes);
            return false;
        }
        if (isReceive && field.endian != "big" && field.endian != "little") {
            m_lastError = QString("无效的字节序: %1").arg(field.endian);
            return false;
        }
    } else {
        if (field.values.isEmpty()) {
            m_lastError = QString("%1字段值不能为空").arg(field.type);
            return false;
        }
    }

    return true;
}

QList<int> JsonConfigParser::jsonArrayToIntList(const QJsonArray &array)
{
    QList<int> list;
    for (const QJsonValue &value : array) {
        if (value.isString()) {
            // 处理16进制字符串格式，如 "0xAA", "0x1B" 等
            QString hexStr = value.toString().trimmed();
            bool ok;
            int intValue;

            if (hexStr.startsWith("0x", Qt::CaseInsensitive) || hexStr.startsWith("0X")) {
                // 16进制格式：0xAA 或 0XAA
                intValue = hexStr.mid(2).toInt(&ok, 16);
            } else if (hexStr.length() <= 2 && hexStr.contains(QRegularExpression("^[0-9A-Fa-f]+$"))) {
                // 纯16进制字符串：AA
                intValue = hexStr.toInt(&ok, 16);
            } else {
                // 尝试作为十进制解析
                intValue = hexStr.toInt(&ok, 10);
            }

            if (ok && intValue >= 0 && intValue <= 255) {
                list << intValue;
                qDebug() << "解析16进制值:" << hexStr << "->" << intValue;
            } else {
                qDebug() << "无效的16进制值:" << hexStr << "，使用默认值0";
                list << 0;
            }
        } else {
            // 数字格式，直接转换
            int intValue = value.toInt();
            if (intValue >= 0 && intValue <= 255) {
                list << intValue;
            } else {
                qDebug() << "数值超出范围:" << intValue << "，使用默认值0";
                list << 0;
            }
        }
    }
    return list;
}

bool JsonConfigParser::validateConfig()
{
    m_validationErrors.clear();

    if (m_sendFields.isEmpty()) {
        addValidationError("发送字段配置为空");
    }

    if (m_receiveFields.isEmpty()) {
        addValidationError("接收字段配置为空");
    }

    return m_validationErrors.isEmpty();
}

void JsonConfigParser::addValidationError(const QString &error)
{
    m_validationErrors << error;
}

bool JsonConfigParser::isConfigValid() const
{
    return m_validationErrors.isEmpty();
}

QStringList JsonConfigParser::getValidationErrors() const
{
    return m_validationErrors;
}

int JsonConfigParser::getBaudRate() const
{
    return m_rootObject.value("serial_config").toObject().value("baud_rate").toInt(9600);
}

int JsonConfigParser::getDataBits() const
{
    return m_rootObject.value("serial_config").toObject().value("data_bits").toInt(8);
}

int JsonConfigParser::getStopBits() const
{
    return m_rootObject.value("serial_config").toObject().value("stop_bits").toInt(1);
}

QString JsonConfigParser::getParity() const
{
    return m_rootObject.value("serial_config").toObject().value("parity").toString("none");
}

QString JsonConfigParser::getFlowControl() const
{
    return m_rootObject.value("serial_config").toObject().value("flow_control").toString("none");
}

int JsonConfigParser::getMaxPlotPoints() const
{
    return m_rootObject.value("plot_config").toObject().value("max_points").toInt(1000);
}

int JsonConfigParser::getPlotUpdateInterval() const
{
    return m_rootObject.value("plot_config").toObject().value("update_interval_ms").toInt(100);
}

bool JsonConfigParser::isAutoScale() const
{
    return m_rootObject.value("plot_config").toObject().value("auto_scale").toBool(true);
}
