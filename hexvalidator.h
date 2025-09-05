#ifndef HEXVALIDATOR_H
#define HEXVALIDATOR_H

#include <QValidator>
#include <QRegularExpression>
#include <QString>
#include <QStringList>

/**
 * @brief 16进制输入验证器
 * 用于验证用户输入的16进制数据格式
 * 支持格式: "AA BB CC" 或 "AABBCC" 或 "AA,BB,CC"
 */
class HexValidator : public QValidator
{
    Q_OBJECT

public:
    explicit HexValidator(QObject *parent = nullptr);
    ~HexValidator();

    // QValidator接口实现
    State validate(QString &input, int &pos) const override;
    void fixup(QString &input) const override;

    // 静态工具方法
    static bool isValidHexString(const QString &input);
    static QList<int> hexStringToBytes(const QString &input);
    static QString bytesToHexString(const QList<int> &bytes, const QString &separator = " ");
    static QString formatHexString(const QString &input, const QString &separator = " ");
    
    // 配置方法
    void setMaxBytes(int maxBytes);
    void setMinBytes(int minBytes);
    void setSeparator(const QString &separator);
    void setAllowEmpty(bool allow);

private:
    QRegularExpression m_hexRegex;      // 16进制正则表达式
    int m_maxBytes;                     // 最大字节数限制
    int m_minBytes;                     // 最小字节数限制
    QString m_separator;                // 分隔符
    bool m_allowEmpty;                  // 是否允许空输入
    
    // 私有方法
    void updateRegex();
    bool isValidHexChar(QChar c) const;
    QString cleanHexString(const QString &input) const;
    int countHexBytes(const QString &input) const;
};

#endif // HEXVALIDATOR_H
