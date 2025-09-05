#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QDebug>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_serialManager(nullptr)
    , m_configParser(nullptr)
    , m_frameParser(nullptr)
    , m_plotManager(nullptr)
    , m_customPlot(nullptr)
    , m_hexValidator(nullptr)
    , m_labelTime(nullptr)
    , m_labelSentBytes(nullptr)
    , m_labelReceivedBytes(nullptr)
    , m_labelErrorCount(nullptr)
    , m_statusTimer(nullptr)
    , m_totalSentBytes(0)
    , m_totalReceivedBytes(0)
    , m_errorCount(0)
{
    ui->setupUi(this);

    // 初始化各个模块
    initializeUI();
    initializeConnections();
    initializeStatusBar();
    initializePlotWidget();

    // 加载默认配置
    loadDefaultConfig();

    qDebug() << "Qt Serial Host Pro 主窗口初始化完成";
}

MainWindow::~MainWindow()
{
    // 清理资源
    if (m_serialManager) {
        m_serialManager->closePort();
    }

    if (m_statusTimer) {
        m_statusTimer->stop();
    }

    delete ui;
    qDebug() << "Qt Serial Host Pro 主窗口已销毁";
}

void MainWindow::initializeUI()
{
    // 设置窗口属性
    setWindowTitle("Qt Serial Host Pro - 串口上位机");
    setMinimumSize(1280, 720);

    // 初始化核心模块
    m_serialManager = new SerialManager(this);
    m_configParser = new JsonConfigParser(this);
    m_frameParser = new DataFrameParser(this);
    m_hexValidator = new HexValidator(this);

    // 设置输入验证器
    m_hexValidator->setMaxBytes(256);
    m_hexValidator->setSeparator(" ");

    // 设置串口列表
    setupSerialPortList();

    // 设置串口参数默认值
    setupSerialParameters();

    // 设置表格
    setupSendTable();
    setupReceiveTable();

    // 初始化连接状态
    updateConnectionStatus(false);

    qDebug() << "界面初始化完成";
}

void MainWindow::initializeConnections()
{
    // 串口连接相关信号
    connect(ui->pushButton_connect, &QPushButton::clicked, this, &MainWindow::onConnectButtonClicked);
    connect(ui->comboBox_port, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onPortSelectionChanged);
    connect(m_serialManager, &SerialManager::connectionStatusChanged, this, &MainWindow::onConnectionStatusChanged);
    connect(m_serialManager, &SerialManager::connectionError, this, &MainWindow::onConnectionError);

    // 数据发送相关信号
    connect(ui->pushButton_send, &QPushButton::clicked, this, &MainWindow::onSendButtonClicked);
    connect(ui->checkBox_periodicSend, &QCheckBox::toggled, this, &MainWindow::onPeriodicSendToggled);
    connect(ui->spinBox_sendInterval, QOverload<int>::of(&QSpinBox::valueChanged), this, &MainWindow::onSendIntervalChanged);
    connect(m_serialManager, &SerialManager::dataSent, this, &MainWindow::onDataSent);
    connect(m_serialManager, &SerialManager::sendError, this, &MainWindow::onSendError);

    // 数据接收相关信号
    connect(m_serialManager, &SerialManager::dataReceived, this, &MainWindow::onDataReceived);
    connect(m_frameParser, &DataFrameParser::framesParsed, this, &MainWindow::onFramesParsed);
    connect(m_frameParser, &DataFrameParser::parsingError, this, &MainWindow::onParsingError);
    connect(ui->pushButton_clearReceive, &QPushButton::clicked, this, &MainWindow::onClearReceiveClicked);

    // 绘图相关信号
    connect(ui->pushButton_startPlot, &QPushButton::clicked, this, &MainWindow::onStartPlotClicked);
    connect(ui->pushButton_pausePlot, &QPushButton::clicked, this, &MainWindow::onPausePlotClicked);
    connect(ui->pushButton_clearPlot, &QPushButton::clicked, this, &MainWindow::onClearPlotClicked);
    connect(ui->pushButton_exportCSV, &QPushButton::clicked, this, &MainWindow::onExportCSVClicked);
    connect(ui->pushButton_exportPNG, &QPushButton::clicked, this, &MainWindow::onExportPNGClicked);

    // 配置相关信号
    connect(ui->pushButton_loadConfig, &QPushButton::clicked, this, &MainWindow::onLoadConfigClicked);
    connect(m_configParser, &JsonConfigParser::configLoaded, this, &MainWindow::onConfigLoaded);
    connect(m_configParser, &JsonConfigParser::configError, this, &MainWindow::onConfigError);

    // 菜单动作信号
    connect(ui->action_loadConfig, &QAction::triggered, this, &MainWindow::onActionLoadConfig);
    connect(ui->action_saveConfig, &QAction::triggered, this, &MainWindow::onActionSaveConfig);
    connect(ui->action_exportData, &QAction::triggered, this, &MainWindow::onActionExportData);
    connect(ui->action_exit, &QAction::triggered, this, &MainWindow::onActionExit);
    connect(ui->action_clearAll, &QAction::triggered, this, &MainWindow::onActionClearAll);
    connect(ui->action_resetStatistics, &QAction::triggered, this, &MainWindow::onActionResetStatistics);
    connect(ui->action_about, &QAction::triggered, this, &MainWindow::onActionAbout);

    // 统计信息信号
    connect(m_serialManager, &SerialManager::bytesReceived, this, &MainWindow::onBytesReceived);
    connect(m_serialManager, &SerialManager::bytesSent, this, &MainWindow::onBytesSent);
    connect(m_frameParser, &DataFrameParser::statisticsUpdated, this, &MainWindow::onStatisticsUpdated);

    qDebug() << "信号连接初始化完成";
}

void MainWindow::initializeStatusBar()
{
    // 创建状态栏标签，设置合适的最小宽度避免重叠
    m_labelTime = new QLabel("时间: --:--:--", this);
    m_labelTime->setMinimumWidth(120);
    m_labelTime->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    m_labelSentBytes = new QLabel("发送: 0 字节", this);
    m_labelSentBytes->setMinimumWidth(100);
    m_labelSentBytes->setAlignment(Qt::AlignCenter);

    m_labelReceivedBytes = new QLabel("接收: 0 字节", this);
    m_labelReceivedBytes->setMinimumWidth(100);
    m_labelReceivedBytes->setAlignment(Qt::AlignCenter);

    m_labelErrorCount = new QLabel("错误: 0", this);
    m_labelErrorCount->setMinimumWidth(80);
    m_labelErrorCount->setAlignment(Qt::AlignCenter);

    // 设置标签样式，添加边距
    QString labelStyle = "QLabel { margin-left: 10px; margin-right: 10px; }";
    m_labelTime->setStyleSheet(labelStyle);
    m_labelSentBytes->setStyleSheet(labelStyle);
    m_labelReceivedBytes->setStyleSheet(labelStyle);
    m_labelErrorCount->setStyleSheet(labelStyle);

    // 添加到状态栏，使用addWidget和addPermanentWidget合理分布
    ui->statusbar->addWidget(m_labelTime);
    ui->statusbar->addPermanentWidget(m_labelSentBytes);
    ui->statusbar->addPermanentWidget(m_labelReceivedBytes);
    ui->statusbar->addPermanentWidget(m_labelErrorCount);

    // 创建状态更新定时器
    m_statusTimer = new QTimer(this);
    connect(m_statusTimer, &QTimer::timeout, this, &MainWindow::updateStatusBar);
    m_statusTimer->start(1000); // 每秒更新一次

    qDebug() << "状态栏初始化完成";
}

void MainWindow::initializePlotWidget()
{
    // 创建QCustomPlot控件
    m_customPlot = new QCustomPlot(this);

    // 将绘图控件添加到布局中
    QVBoxLayout *plotLayout = new QVBoxLayout(ui->widget_plot);
    plotLayout->setContentsMargins(0, 0, 0, 0);
    plotLayout->addWidget(m_customPlot);

    // 创建绘图管理器
    m_plotManager = new PlotManager(m_customPlot, this);

    // 连接绘图相关信号
    connect(m_frameParser, &DataFrameParser::framesParsed, m_plotManager, &PlotManager::onDataReceived);

    qDebug() << "绘图控件初始化完成";
}

void MainWindow::setupSerialPortList()
{
    // 清空现有项目
    ui->comboBox_port->clear();

    // 获取可用串口列表
    QStringList ports = m_serialManager->getAvailablePorts();

    if (ports.isEmpty()) {
        ui->comboBox_port->addItem("未找到串口设备");
        ui->pushButton_connect->setEnabled(false);
    } else {
        ui->comboBox_port->addItems(ports);
        ui->pushButton_connect->setEnabled(true);
    }

    qDebug() << "串口列表设置完成，共" << ports.size() << "个设备";
}

void MainWindow::setupSerialParameters()
{
    // 设置数据位默认值（8位）
    ui->comboBox_databits->setCurrentText("8");

    // 设置停止位默认值（1位）
    ui->comboBox_stopbits->setCurrentText("1");

    // 设置校验位默认值（无校验）
    ui->comboBox_parity->setCurrentText("无校验");

    // 设置流控制默认值（无流控）
    ui->comboBox_flowcontrol->setCurrentText("无流控");

    qDebug() << "串口参数默认值设置完成";
}

void MainWindow::setupSendTable()
{
    // 设置表格基本属性
    ui->tableWidget_send->setRowCount(2);
    ui->tableWidget_send->setVerticalHeaderLabels(QStringList() << "字段名" << "数据值(16进制)");
    ui->tableWidget_send->setAlternatingRowColors(true);
    ui->tableWidget_send->setSelectionBehavior(QAbstractItemView::SelectColumns);

    qDebug() << "发送数据表格设置完成";
}

void MainWindow::setupReceiveTable()
{
    // 设置表格基本属性
    ui->tableWidget_receive->setRowCount(2);
    ui->tableWidget_receive->setVerticalHeaderLabels(QStringList() << "字段名" << "当前值");
    ui->tableWidget_receive->setAlternatingRowColors(true);
    ui->tableWidget_receive->setSelectionBehavior(QAbstractItemView::SelectColumns);

    qDebug() << "接收数据表格设置完成";
}

void MainWindow::setupPlotFieldCheckboxes()
{
    // 清空现有复选框
    QLayout *layout = ui->frame_plot_checkboxes->layout();
    QLayoutItem *item;
    while ((item = layout->takeAt(0)) != nullptr) {
        delete item->widget();
        delete item;
    }

    // 根据配置添加复选框
    if (m_configParser) {
        QStringList plotFields = m_configParser->getPlotFields();
        for (const QString &fieldName : plotFields) {
            QCheckBox *checkBox = new QCheckBox(fieldName, this);
            checkBox->setChecked(true);
            connect(checkBox, &QCheckBox::toggled, this, &MainWindow::onPlotFieldToggled);
            layout->addWidget(checkBox);

            // 添加对应的绘图曲线
            if (m_plotManager) {
                m_plotManager->addCurve(fieldName);
            }
        }
    }

    qDebug() << "绘图字段复选框设置完成";
}

void MainWindow::updateConnectionStatus(bool connected)
{
    if (connected) {
        ui->pushButton_connect->setText("断开");
        ui->label_status->setStyleSheet("background-color: green; border-radius: 10px;");
        ui->comboBox_port->setEnabled(false);
        ui->comboBox_baudrate->setEnabled(false);
        ui->comboBox_databits->setEnabled(false);
        ui->comboBox_stopbits->setEnabled(false);
        ui->comboBox_parity->setEnabled(false);
        ui->comboBox_flowcontrol->setEnabled(false);
    } else {
        ui->pushButton_connect->setText("连接");
        ui->label_status->setStyleSheet("background-color: red; border-radius: 10px;");
        ui->comboBox_port->setEnabled(true);
        ui->comboBox_baudrate->setEnabled(true);
        ui->comboBox_databits->setEnabled(true);
        ui->comboBox_stopbits->setEnabled(true);
        ui->comboBox_parity->setEnabled(true);
        ui->comboBox_flowcontrol->setEnabled(true);
    }

    qDebug() << "连接状态更新:" << (connected ? "已连接" : "已断开");
}

void MainWindow::loadDefaultConfig()
{
    QString configPath = "config.json";
    if (m_configParser->loadConfig(configPath)) {
        qDebug() << "默认配置加载成功";
    } else {
        qDebug() << "默认配置加载失败:" << m_configParser->getLastError();
        QMessageBox::warning(this, "配置加载失败",
                           "无法加载默认配置文件 config.json\n" + m_configParser->getLastError());
    }
}

void MainWindow::resetStatistics()
{
    m_totalSentBytes = 0;
    m_totalReceivedBytes = 0;
    m_errorCount = 0;

    if (m_frameParser) {
        m_frameParser->resetStatistics();
    }

    updateStatusBar();
    qDebug() << "统计信息已重置";
}

// 槽函数实现
void MainWindow::onConnectButtonClicked()
{
    if (m_serialManager->isConnected()) {
        // 断开连接
        m_serialManager->closePort();
    } else {
        // 建立连接
        QString portName = ui->comboBox_port->currentText();
        int baudRate = ui->comboBox_baudrate->currentText().toInt();

        if (portName.isEmpty() || portName == "未找到串口设备") {
            QMessageBox::warning(this, "连接失败", "请选择有效的串口设备");
            return;
        }

        // 获取界面上的串口参数
        QSerialPort::DataBits dataBits = getDataBitsFromUI();
        QSerialPort::Parity parity = getParityFromUI();
        QSerialPort::StopBits stopBits = getStopBitsFromUI();
        QSerialPort::FlowControl flowControl = getFlowControlFromUI();

        qDebug() << "连接串口参数 - 端口:" << portName << "波特率:" << baudRate
                 << "数据位:" << dataBits << "校验位:" << parity
                 << "停止位:" << stopBits << "流控制:" << flowControl;

        m_serialManager->openPort(portName, baudRate, dataBits, parity, stopBits, flowControl);
    }
}

void MainWindow::onConnectionStatusChanged(bool connected)
{
    updateConnectionStatus(connected);

    if (connected) {
        ui->statusbar->showMessage("串口连接成功", 3000);
    } else {
        ui->statusbar->showMessage("串口已断开连接", 3000);
    }
}

void MainWindow::onConnectionError(const QString &error)
{
    QMessageBox::critical(this, "连接错误", error);
    updateConnectionStatus(false);
    m_errorCount++;
}

void MainWindow::onSendButtonClicked()
{
    if (!m_serialManager->isConnected()) {
        QMessageBox::warning(this, "发送失败", "串口未连接");
        return;
    }

    if (!m_configParser) {
        QMessageBox::warning(this, "发送失败", "配置未加载");
        return;
    }

    // 获取发送数据
    QMap<QString, QList<int>> sendData = getSendData();

    // 组装数据帧
    QByteArray frame = m_configParser->assembleSendFrame(sendData);

    // 发送数据
    m_serialManager->sendData(frame);
}

void MainWindow::onPeriodicSendToggled(bool enabled)
{
    if (!m_serialManager->isConnected()) {
        ui->checkBox_periodicSend->setChecked(false);
        QMessageBox::warning(this, "定时发送失败", "串口未连接");
        return;
    }

    if (enabled) {
        // 开始定时发送
        QMap<QString, QList<int>> sendData = getSendData();
        QByteArray frame = m_configParser->assembleSendFrame(sendData);
        int interval = ui->spinBox_sendInterval->value();
        m_serialManager->startPeriodicSend(frame, interval);
    } else {
        // 停止定时发送
        m_serialManager->stopPeriodicSend();
    }
}

void MainWindow::onDataReceived(const QByteArray &data)
{
    if (m_frameParser) {
        m_frameParser->processReceivedData(data);
    }
}

void MainWindow::onFramesParsed(const QList<ParsedDataField> &fields)
{
    updateReceiveTable(fields);
    ui->label_receive_status->setText("状态: 数据解析成功");
}

void MainWindow::onParsingError(const QString &error)
{
    ui->label_receive_status->setText("状态: " + error);
    m_errorCount++;
}

void MainWindow::onStartPlotClicked()
{
    if (m_plotManager) {
        m_plotManager->startPlotting();
        ui->pushButton_startPlot->setEnabled(false);
        ui->pushButton_pausePlot->setEnabled(true);
    }
}

void MainWindow::onPausePlotClicked()
{
    if (m_plotManager) {
        if (m_plotManager->isPlotting() && !m_plotManager->isPaused()) {
            // 当前正在绘图且未暂停，执行暂停
            m_plotManager->pausePlotting();
            ui->pushButton_pausePlot->setText("继续");
            qDebug() << "绘图已暂停";
        } else if (m_plotManager->isPaused()) {
            // 当前已暂停，执行继续
            m_plotManager->startPlotting();
            ui->pushButton_pausePlot->setText("暂停");
            qDebug() << "绘图已继续";
        }
    }
}

void MainWindow::onClearPlotClicked()
{
    if (m_plotManager) {
        m_plotManager->clearPlotData();

        // 重置绘图按钮状态
        ui->pushButton_startPlot->setEnabled(true);
        ui->pushButton_pausePlot->setEnabled(false);
        ui->pushButton_pausePlot->setText("暂停");

        qDebug() << "绘图数据已清空，按钮状态已重置";
    }
}

void MainWindow::onLoadConfigClicked()
{
    QString fileName = QFileDialog::getOpenFileName(this,
                                                   "加载配置文件",
                                                   ".",
                                                   "JSON文件 (*.json)");
    if (!fileName.isEmpty()) {
        m_configParser->loadConfig(fileName);
    }
}

void MainWindow::onConfigLoaded()
{
    // 设置数据帧解析器配置
    m_frameParser->setConfig(m_configParser);

    // 更新发送表格
    updateSendTable();

    // 设置绘图字段复选框
    setupPlotFieldCheckboxes();

    ui->statusbar->showMessage("配置加载成功", 3000);
    qDebug() << "配置加载完成，界面已更新";
}

void MainWindow::onConfigError(const QString &error)
{
    QMessageBox::critical(this, "配置错误", error);
    m_errorCount++;
}

void MainWindow::updateStatusBar()
{
    // 更新时间显示
    QString currentTime = QDateTime::currentDateTime().toString("hh:mm:ss");
    m_labelTime->setText("时间: " + currentTime);

    // 更新字节计数
    m_labelSentBytes->setText(QString("发送: %1 字节").arg(m_totalSentBytes));
    m_labelReceivedBytes->setText(QString("接收: %1 字节").arg(m_totalReceivedBytes));
    m_labelErrorCount->setText(QString("错误: %1").arg(m_errorCount));
}

void MainWindow::onBytesReceived(qint64 bytes)
{
    m_totalReceivedBytes = bytes;
}

void MainWindow::onBytesSent(qint64 bytes)
{
    m_totalSentBytes = bytes;
}

void MainWindow::onStatisticsUpdated(int validFrames, int invalidFrames)
{
    Q_UNUSED(validFrames)
    m_errorCount += invalidFrames;
}

QMap<QString, QList<int>> MainWindow::getSendData()
{
    QMap<QString, QList<int>> dataMap;

    if (!m_configParser) {
        return dataMap;
    }

    // 从发送表格中获取数据
    QList<FrameField> sendFields = m_configParser->getSendFrameFields();
    int columnIndex = 0;

    for (const FrameField &field : sendFields) {
        if (field.type == "data") {
            QTableWidgetItem *item = ui->tableWidget_send->item(1, columnIndex);
            if (item && !item->text().isEmpty()) {
                // 解析16进制输入
                QList<int> bytes = HexValidator::hexStringToBytes(item->text());
                dataMap[field.name] = bytes;
            }
            columnIndex++;
        }
    }

    return dataMap;
}

void MainWindow::updateSendTable()
{
    if (!m_configParser) {
        return;
    }

    QList<FrameField> sendFields = m_configParser->getSendFrameFields();
    QStringList dataFieldNames;

    // 收集数据字段名称
    for (const FrameField &field : sendFields) {
        if (field.type == "data") {
            dataFieldNames << field.name;
        }
    }

    // 设置表格列数和表头
    ui->tableWidget_send->setColumnCount(dataFieldNames.size());
    ui->tableWidget_send->setHorizontalHeaderLabels(dataFieldNames);

    // 填充默认值
    int columnIndex = 0;
    for (const FrameField &field : sendFields) {
        if (field.type == "data") {
            // 字段名
            ui->tableWidget_send->setItem(0, columnIndex, new QTableWidgetItem(field.name));

            // 默认值
            QString defaultHex = HexValidator::bytesToHexString(field.defaultValue);
            QTableWidgetItem *valueItem = new QTableWidgetItem(defaultHex);
            valueItem->setData(Qt::UserRole, QVariant::fromValue(field.defaultValue));
            ui->tableWidget_send->setItem(1, columnIndex, valueItem);

            columnIndex++;
        }
    }

    qDebug() << "发送表格更新完成，共" << dataFieldNames.size() << "个数据字段";
}

void MainWindow::updateReceiveTable(const QList<ParsedDataField> &fields)
{
    // 设置表格列数和表头
    QStringList fieldNames;
    for (const ParsedDataField &field : fields) {
        fieldNames << field.name;
    }

    ui->tableWidget_receive->setColumnCount(fieldNames.size());
    ui->tableWidget_receive->setHorizontalHeaderLabels(fieldNames);

    // 填充数据
    for (int i = 0; i < fields.size(); ++i) {
        const ParsedDataField &field = fields[i];

        // 字段名
        ui->tableWidget_receive->setItem(0, i, new QTableWidgetItem(field.name));

        // 转换值和原始值
        QString rawHex = HexValidator::bytesToHexString(field.rawValues);
        QString displayText = QString("%1 (%2)").arg(field.convertedValue, 0, 'f', 2).arg(rawHex);
        ui->tableWidget_receive->setItem(1, i, new QTableWidgetItem(displayText));
    }

    qDebug() << "接收表格更新完成，共" << fields.size() << "个数据字段";
}

// 菜单动作实现
void MainWindow::onActionLoadConfig()
{
    onLoadConfigClicked();
}

void MainWindow::onActionSaveConfig()
{
    QString fileName = QFileDialog::getSaveFileName(this,
                                                   "保存配置文件",
                                                   "config.json",
                                                   "JSON文件 (*.json)");
    if (!fileName.isEmpty()) {
        // TODO: 实现配置保存功能
        QMessageBox::information(this, "提示", "配置保存功能待实现");
    }
}

void MainWindow::onActionExportData()
{
    onExportCSVClicked();
}

void MainWindow::onActionExit()
{
    close();
}

void MainWindow::onActionClearAll()
{
    // 清空接收数据
    onClearReceiveClicked();

    // 清空绘图数据
    onClearPlotClicked();

    // 重置统计信息
    resetStatistics();

    QMessageBox::information(this, "提示", "所有数据已清空");
}

void MainWindow::onActionResetStatistics()
{
    resetStatistics();
    QMessageBox::information(this, "提示", "统计信息已重置");
}

void MainWindow::onActionAbout()
{
    QString aboutText =
        "<h3>Qt Serial Host Pro</h3>"
        "<p>版本: 1.0.0</p>"
        "<p>一个基于Qt 6.9的专业串口上位机软件</p>"
        "<p><b>主要特性:</b></p>"
        "<ul>"
        "<li>多线程串口通信</li>"
        "<li>JSON配置的帧格式解析</li>"
        "<li>实时数据绘图</li>"
        "<li>16进制数据输入验证</li>"
        "<li>数据导出功能</li>"
        "</ul>"
        "<p><b>目标用户:</b> 嵌入式开发者、硬件测试工程师</p>"
        "<p>© 2025 Qt Serial Host Pro</p>";

    QMessageBox::about(this, "关于 Qt Serial Host Pro", aboutText);
}

// 其他槽函数实现
void MainWindow::onPortSelectionChanged()
{
    // 端口选择改变时的处理
    qDebug() << "串口选择已改变:" << ui->comboBox_port->currentText();
}

void MainWindow::onSendIntervalChanged(int interval)
{
    // 如果正在定时发送，更新间隔
    if (ui->checkBox_periodicSend->isChecked() && m_serialManager->isConnected()) {
        QMap<QString, QList<int>> sendData = getSendData();
        QByteArray frame = m_configParser->assembleSendFrame(sendData);
        m_serialManager->startPeriodicSend(frame, interval);
    }

    qDebug() << "发送间隔已更改为:" << interval << "ms";
}

void MainWindow::onDataSent(const QByteArray &data)
{
    qDebug() << "数据发送成功:" << data.toHex(' ').toUpper();
}

void MainWindow::onSendError(const QString &error)
{
    QMessageBox::warning(this, "发送错误", error);
    m_errorCount++;
}

void MainWindow::onClearReceiveClicked()
{
    // 清空接收表格
    ui->tableWidget_receive->clearContents();
    ui->tableWidget_receive->setColumnCount(0);

    // 清空数据帧解析器缓冲区
    if (m_frameParser) {
        m_frameParser->clearBuffer();
    }

    ui->label_receive_status->setText("状态: 等待数据");
    qDebug() << "接收数据已清空";
}

void MainWindow::onPlotFieldToggled(bool enabled)
{
    QCheckBox *checkBox = qobject_cast<QCheckBox*>(sender());
    if (checkBox && m_plotManager) {
        QString fieldName = checkBox->text();
        m_plotManager->setCurveEnabled(fieldName, enabled);
        qDebug() << "绘图字段" << fieldName << "启用状态:" << enabled;
    }
}

void MainWindow::onExportCSVClicked()
{
    if (!m_plotManager) {
        QMessageBox::warning(this, "导出失败", "绘图管理器未初始化");
        return;
    }

    QString fileName = QFileDialog::getSaveFileName(this,
                                                   "导出CSV文件",
                                                   "data.csv",
                                                   "CSV文件 (*.csv)");
    if (!fileName.isEmpty()) {
        if (m_plotManager->exportToCSV(fileName)) {
            QMessageBox::information(this, "导出成功", "数据已导出到: " + fileName);
        }
    }
}

void MainWindow::onExportPNGClicked()
{
    if (!m_plotManager) {
        QMessageBox::warning(this, "导出失败", "绘图管理器未初始化");
        return;
    }

    QString fileName = QFileDialog::getSaveFileName(this,
                                                   "导出图片",
                                                   "plot.png",
                                                   "PNG文件 (*.png)");
    if (!fileName.isEmpty()) {
        if (m_plotManager->exportToPNG(fileName, 1200, 800)) {
            QMessageBox::information(this, "导出成功", "图片已导出到: " + fileName);
        }
    }
}

QSerialPort::DataBits MainWindow::getDataBitsFromUI()
{
    QString dataBitsText = ui->comboBox_databits->currentText();
    if (dataBitsText == "5") return QSerialPort::Data5;
    else if (dataBitsText == "6") return QSerialPort::Data6;
    else if (dataBitsText == "7") return QSerialPort::Data7;
    else return QSerialPort::Data8; // 默认8位
}

QSerialPort::StopBits MainWindow::getStopBitsFromUI()
{
    QString stopBitsText = ui->comboBox_stopbits->currentText();
    if (stopBitsText == "1.5") return QSerialPort::OneAndHalfStop;
    else if (stopBitsText == "2") return QSerialPort::TwoStop;
    else return QSerialPort::OneStop; // 默认1位
}

QSerialPort::Parity MainWindow::getParityFromUI()
{
    QString parityText = ui->comboBox_parity->currentText();
    if (parityText == "奇校验") return QSerialPort::OddParity;
    else if (parityText == "偶校验") return QSerialPort::EvenParity;
    else if (parityText == "标记校验") return QSerialPort::MarkParity;
    else if (parityText == "空格校验") return QSerialPort::SpaceParity;
    else return QSerialPort::NoParity; // 默认无校验
}

QSerialPort::FlowControl MainWindow::getFlowControlFromUI()
{
    QString flowControlText = ui->comboBox_flowcontrol->currentText();
    if (flowControlText == "硬件流控") return QSerialPort::HardwareControl;
    else if (flowControlText == "软件流控") return QSerialPort::SoftwareControl;
    else return QSerialPort::NoFlowControl; // 默认无流控
}
