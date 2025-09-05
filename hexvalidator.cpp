#include "hexvalidator.h"
#include <QDebug>

HexValidator::HexValidator(QObject *parent)
    : QValidator(parent)
    , m_maxBytes(256)
    , m_minBytes(0)
    , m_separator(" ")
    , m_allowEmpty(true)
{
    updateRegex();
    qDebug() << "16进制验证器初始化完成";
}

HexValidator::~HexValidator()
{
    qDebug() << "16进制验证器已销毁";
}

QValidator::State HexValidator::validate(QString &input, int &pos) const
{
    Q_UNUSED(pos)
    
    // 空输入处理
    if (input.isEmpty()) {
        return m_allowEmpty ? Acceptable : Invalid;
    }
    
    // 清理输入字符串
    QString cleaned = cleanHexString(input);
    
    // 检查是否只包含有效的16进制字符和分隔符
    for (const QChar &c : cleaned) {
        if (!isValidHexChar(c) && c != m_separator) {
            return Invalid;
        }
    }
    
    // 检查字节数限制
    int byteCount = countHexBytes(cleaned);
    if (byteCount > m_maxBytes) {
        return Invalid;
    }
    
    // 使用正则表达式验证格式
    if (m_hexRegex.match(cleaned).hasMatch()) {
        if (byteCount >= m_minBytes) {
            return Acceptable;
        } else {
            return Intermediate;
        }
    }
    
    // 检查是否为部分有效输入
    QString partial = cleaned;
    if (partial.endsWith(m_separator)) {
        partial.chop(m_separator.length());
    }
    
    if (m_hexRegex.match(partial).hasMatch() || 
        (partial.length() % 2 == 1 && isValidHexString(partial + "0"))) {
        return Intermediate;
    }
    
    return Invalid;
}

void HexValidator::fixup(QString &input) const
{
    // 清理和格式化输入
    input = formatHexString(input, m_separator);
    qDebug() << "修正输入:" << input;
}

bool HexValidator::isValidHexString(const QString &input)
{
    if (input.isEmpty()) {
        return true;
    }
    
    QRegularExpression hexRegex("^[0-9A-Fa-f\\s,]+$");
    return hexRegex.match(input).hasMatch();
}

QList<int> HexValidator::hexStringToBytes(const QString &input)
{
    QList<int> bytes;
    
    if (input.isEmpty()) {
        return bytes;
    }
    
    // 移除所有非16进制字符
    QString cleaned;
    for (const QChar &c : input) {
        if (c.isDigit() || (c.toLower() >= 'a' && c.toLower() <= 'f')) {
            cleaned.append(c.toUpper());
        }
    }
    
    // 确保偶数长度
    if (cleaned.length() % 2 != 0) {
        cleaned.prepend('0');
    }
    
    // 转换为字节
    for (int i = 0; i < cleaned.length(); i += 2) {
        QString hexByte = cleaned.mid(i, 2);
        bool ok;
        int byteValue = hexByte.toInt(&ok, 16);
        if (ok) {
            bytes.append(byteValue);
        }
    }
    
    qDebug() << "16进制字符串转字节:" << input << "->" << bytes;
    return bytes;
}

QString HexValidator::bytesToHexString(const QList<int> &bytes, const QString &separator)
{
    QStringList hexStrings;
    
    for (int byte : bytes) {
        hexStrings << QString("%1").arg(byte & 0xFF, 2, 16, QChar('0')).toUpper();
    }
    
    QString result = hexStrings.join(separator);
    qDebug() << "字节转16进制字符串:" << bytes << "->" << result;
    return result;
}

QString HexValidator::formatHexString(const QString &input, const QString &separator)
{
    if (input.isEmpty()) {
        return QString();
    }
    
    // 提取所有16进制字符
    QString cleaned;
    for (const QChar &c : input) {
        if (c.isDigit() || (c.toLower() >= 'a' && c.toLower() <= 'f')) {
            cleaned.append(c.toUpper());
        }
    }
    
    // 按字节分组
    QStringList groups;
    for (int i = 0; i < cleaned.length(); i += 2) {
        QString group = cleaned.mid(i, 2);
        if (group.length() == 1) {
            group.prepend('0');
        }
        groups << group;
    }
    
    return groups.join(separator);
}

void HexValidator::setMaxBytes(int maxBytes)
{
    m_maxBytes = qMax(0, maxBytes);
    updateRegex();
    qDebug() << "设置最大字节数:" << m_maxBytes;
}

void HexValidator::setMinBytes(int minBytes)
{
    m_minBytes = qMax(0, minBytes);
    qDebug() << "设置最小字节数:" << m_minBytes;
}

void HexValidator::setSeparator(const QString &separator)
{
    m_separator = separator;
    updateRegex();
    qDebug() << "设置分隔符:" << m_separator;
}

void HexValidator::setAllowEmpty(bool allow)
{
    m_allowEmpty = allow;
    qDebug() << "设置允许空输入:" << m_allowEmpty;
}

void HexValidator::updateRegex()
{
    QString pattern;
    if (m_separator.isEmpty()) {
        // 无分隔符格式: AABBCC
        pattern = "^[0-9A-Fa-f]*$";
    } else {
        // 有分隔符格式: AA BB CC
        QString escapedSep = QRegularExpression::escape(m_separator);
        pattern = QString("^([0-9A-Fa-f]{2}(%1[0-9A-Fa-f]{2})*)?$").arg(escapedSep);
    }
    
    m_hexRegex.setPattern(pattern);
    qDebug() << "更新正则表达式:" << pattern;
}

bool HexValidator::isValidHexChar(QChar c) const
{
    return c.isDigit() || (c.toLower() >= 'a' && c.toLower() <= 'f');
}

QString HexValidator::cleanHexString(const QString &input) const
{
    QString result = input.trimmed().toUpper();
    
    // 移除多余的空白字符
    result = result.simplified();
    
    return result;
}

int HexValidator::countHexBytes(const QString &input) const
{
    QString cleaned;
    for (const QChar &c : input) {
        if (isValidHexChar(c)) {
            cleaned.append(c);
        }
    }
    
    return (cleaned.length() + 1) / 2;
}
