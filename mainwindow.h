#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTimer>
#include <QLabel>
#include <QComboBox>
#include <QPushButton>
#include <QTableWidget>
#include <QCheckBox>
#include <QSpinBox>
#include <QFileDialog>
#include <QMessageBox>
#include <QDateTime>
#include <QVBoxLayout>

// 自定义类包含
#include "serialmanager.h"
#include "jsonconfigparser.h"
#include "dataframeparser.h"
#include "hexvalidator.h"
#include "plotmanager.h"
#include "qcustomplot.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

/**
 * @brief 主窗口类
 * Qt Serial Host Pro的主界面，负责整合所有功能模块
 * 实现串口通信、数据解析、实时绘图的用户界面
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    // 串口连接相关
    void onConnectButtonClicked();
    void onPortSelectionChanged();
    void onConnectionStatusChanged(bool connected);
    void onConnectionError(const QString &error);

    // 数据发送相关
    void onSendButtonClicked();
    void onPeriodicSendToggled(bool enabled);
    void onSendIntervalChanged(int interval);
    void onDataSent(const QByteArray &data);
    void onSendError(const QString &error);

    // 数据接收相关
    void onDataReceived(const QByteArray &data);
    void onFramesParsed(const QList<ParsedDataField> &fields);
    void onParsingError(const QString &error);
    void onClearReceiveClicked();

    // 绘图相关
    void onStartPlotClicked();
    void onPausePlotClicked();
    void onClearPlotClicked();
    void onPlotFieldToggled(bool enabled);
    void onExportCSVClicked();
    void onExportPNGClicked();

    // 配置相关
    void onLoadConfigClicked();
    void onConfigLoaded();
    void onConfigError(const QString &error);

    // 菜单动作
    void onActionLoadConfig();
    void onActionSaveConfig();
    void onActionExportData();
    void onActionExit();
    void onActionClearAll();
    void onActionResetStatistics();
    void onActionAbout();

    // 统计信息更新
    void onBytesReceived(qint64 bytes);
    void onBytesSent(qint64 bytes);
    void onStatisticsUpdated(int validFrames, int invalidFrames);
    void updateStatusBar();

private:
    Ui::MainWindow *ui;

    // 核心功能模块
    SerialManager *m_serialManager;         // 串口管理器
    JsonConfigParser *m_configParser;       // JSON配置解析器
    DataFrameParser *m_frameParser;         // 数据帧解析器
    PlotManager *m_plotManager;             // 绘图管理器
    QCustomPlot *m_customPlot;              // 绘图控件

    // 输入验证器
    HexValidator *m_hexValidator;           // 16进制验证器

    // 状态栏控件
    QLabel *m_labelTime;                    // 时间显示
    QLabel *m_labelSentBytes;               // 发送字节数
    QLabel *m_labelReceivedBytes;           // 接收字节数
    QLabel *m_labelErrorCount;              // 错误计数

    // 定时器
    QTimer *m_statusTimer;                  // 状态更新定时器

    // 统计信息
    qint64 m_totalSentBytes;                // 总发送字节数
    qint64 m_totalReceivedBytes;            // 总接收字节数
    int m_errorCount;                       // 错误计数

    // 私有方法
    void initializeUI();                    // 初始化界面
    void initializeConnections();           // 初始化信号连接
    void initializeStatusBar();             // 初始化状态栏
    void initializePlotWidget();            // 初始化绘图控件
    void setupSerialPortList();             // 设置串口列表
    void setupSerialParameters();           // 设置串口参数默认值
    void setupSendTable();                  // 设置发送数据表格
    void setupReceiveTable();               // 设置接收数据表格
    void setupPlotFieldCheckboxes();        // 设置绘图字段复选框
    void updateConnectionStatus(bool connected); // 更新连接状态显示
    void updateSendTable();                 // 更新发送表格
    void updateReceiveTable(const QList<ParsedDataField> &fields); // 更新接收表格
    QMap<QString, QList<int>> getSendData(); // 获取发送数据
    void loadDefaultConfig();               // 加载默认配置
    void resetStatistics();                 // 重置统计信息

    // 串口参数转换方法
    QSerialPort::DataBits getDataBitsFromUI();     // 从界面获取数据位
    QSerialPort::StopBits getStopBitsFromUI();     // 从界面获取停止位
    QSerialPort::Parity getParityFromUI();         // 从界面获取校验位
    QSerialPort::FlowControl getFlowControlFromUI(); // 从界面获取流控制
};

#endif // MAINWINDOW_H
