#include "plotmanager.h"
#include <QDebug>
#include <QFileInfo>
#include <QTextStream>

PlotManager::PlotManager(QCustomPlot *plotWidget, QObject *parent)
    : QObject(parent)
    , m_plotWidget(plotWidget)
    , m_updateTimer(new QTimer(this))
    , m_maxDataPoints(1000)
    , m_updateInterval(100)
    , m_autoScale(true)
    , m_timeRange(60.0)
    , m_isPlotting(false)
    , m_isPaused(false)
    , m_currentTime(0.0)
    , m_colorIndex(0)
{
    // 初始化颜色调色板
    m_colorPalette << QColor(31, 119, 180)   // 蓝色
                   << QColor(255, 127, 14)   // 橙色
                   << QColor(44, 160, 44)    // 绿色
                   << QColor(214, 39, 40)    // 红色
                   << QColor(148, 103, 189)  // 紫色
                   << QColor(140, 86, 75)    // 棕色
                   << QColor(227, 119, 194)  // 粉色
                   << QColor(127, 127, 127)  // 灰色
                   << QColor(188, 189, 34)   // 橄榄色
                   << QColor(23, 190, 207);  // 青色
    
    // 连接更新定时器
    connect(m_updateTimer, &QTimer::timeout, this, &PlotManager::updatePlot);
    
    // 初始化绘图控件
    initializePlot();
    
    qDebug() << "绘图管理器初始化完成";
}

PlotManager::~PlotManager()
{
    stopPlotting();
    qDebug() << "绘图管理器已销毁";
}

void PlotManager::startPlotting()
{
    QMutexLocker locker(&m_mutex);

    if (!m_isPlotting || m_isPaused) {
        m_isPlotting = true;
        m_isPaused = false;
        if (m_startTime.isNull()) {
            m_startTime = QDateTime::currentDateTime();
            m_currentTime = 0.0;
        }
        m_updateTimer->start(m_updateInterval);
        emit plottingStarted();
        qDebug() << "开始绘图";
    }
}

void PlotManager::pausePlotting()
{
    QMutexLocker locker(&m_mutex);

    if (m_isPlotting && !m_isPaused) {
        m_isPaused = true;
        m_updateTimer->stop();
        emit plottingPaused();
        qDebug() << "暂停绘图";
    }
}

void PlotManager::stopPlotting()
{
    QMutexLocker locker(&m_mutex);

    if (m_isPlotting) {
        m_isPlotting = false;
        m_isPaused = false;
        m_updateTimer->stop();
        emit plottingStopped();
        qDebug() << "停止绘图";
    }
}

void PlotManager::clearPlotData()
{
    QMutexLocker locker(&m_mutex);
    
    for (auto &curve : m_curves) {
        curve.timeData.clear();
        curve.valueData.clear();
        curve.minValue = std::numeric_limits<double>::max();
        curve.maxValue = std::numeric_limits<double>::lowest();
        if (curve.graph) {
            curve.graph->data()->clear();
        }
    }
    
    m_currentTime = 0.0;
    if (m_plotWidget) {
        m_plotWidget->replot();
    }
    
    qDebug() << "清空绘图数据";
}

bool PlotManager::isPlotting() const
{
    QMutexLocker locker(&m_mutex);
    return m_isPlotting;
}

bool PlotManager::isPaused() const
{
    QMutexLocker locker(&m_mutex);
    return m_isPaused;
}

void PlotManager::addCurve(const QString &name, const QColor &color)
{
    QMutexLocker locker(&m_mutex);
    
    if (m_curves.contains(name) || !m_plotWidget) {
        return;
    }
    
    PlotCurve curve;
    curve.name = name;
    curve.color = color.isValid() ? color : getNextColor();
    curve.enabled = true;
    curve.minValue = std::numeric_limits<double>::max();
    curve.maxValue = std::numeric_limits<double>::lowest();
    
    // 创建QCustomPlot图形对象
    curve.graph = m_plotWidget->addGraph();
    curve.graph->setPen(QPen(curve.color, 2));
    curve.graph->setName(name);
    
    m_curves[name] = curve;
    
    qDebug() << "添加绘图曲线:" << name << "颜色:" << curve.color.name();
}

void PlotManager::removeCurve(const QString &name)
{
    QMutexLocker locker(&m_mutex);
    
    if (!m_curves.contains(name) || !m_plotWidget) {
        return;
    }
    
    PlotCurve &curve = m_curves[name];
    if (curve.graph) {
        m_plotWidget->removeGraph(curve.graph);
    }
    
    m_curves.remove(name);
    
    qDebug() << "移除绘图曲线:" << name;
}

void PlotManager::setCurveEnabled(const QString &name, bool enabled)
{
    QMutexLocker locker(&m_mutex);
    
    if (m_curves.contains(name)) {
        m_curves[name].enabled = enabled;
        if (m_curves[name].graph) {
            m_curves[name].graph->setVisible(enabled);
        }
        qDebug() << "设置曲线" << name << "启用状态:" << enabled;
    }
}

bool PlotManager::isCurveEnabled(const QString &name) const
{
    QMutexLocker locker(&m_mutex);
    return m_curves.contains(name) ? m_curves[name].enabled : false;
}

QStringList PlotManager::getCurveNames() const
{
    QMutexLocker locker(&m_mutex);
    return m_curves.keys();
}

void PlotManager::addDataPoint(const QString &curveName, double value)
{
    QMutexLocker locker(&m_mutex);
    
    if (!m_curves.contains(curveName) || !m_curves[curveName].enabled) {
        return;
    }
    
    PlotCurve &curve = m_curves[curveName];
    double timestamp = getCurrentTimestamp();
    
    // 添加数据点
    curve.timeData.append(timestamp);
    curve.valueData.append(value);
    
    // 更新最值
    curve.minValue = qMin(curve.minValue, value);
    curve.maxValue = qMax(curve.maxValue, value);
    
    // 限制数据点数量
    if (curve.timeData.size() > m_maxDataPoints) {
        curve.timeData.removeFirst();
        curve.valueData.removeFirst();
    }
    
    qDebug() << "添加数据点:" << curveName << "时间:" << timestamp << "值:" << value;
}

void PlotManager::addDataPoints(const QMap<QString, double> &dataPoints)
{
    for (auto it = dataPoints.begin(); it != dataPoints.end(); ++it) {
        addDataPoint(it.key(), it.value());
    }
}

void PlotManager::onDataReceived(const QList<ParsedDataField> &fields)
{
    if (!m_isPlotting) {
        return;
    }
    
    QMap<QString, double> dataPoints;
    for (const ParsedDataField &field : fields) {
        dataPoints[field.name] = field.convertedValue;
    }
    
    addDataPoints(dataPoints);
}

void PlotManager::setMaxDataPoints(int maxPoints)
{
    QMutexLocker locker(&m_mutex);
    m_maxDataPoints = qMax(10, maxPoints);
    qDebug() << "设置最大数据点数:" << m_maxDataPoints;
}

void PlotManager::setUpdateInterval(int intervalMs)
{
    m_updateInterval = qMax(10, intervalMs);
    if (m_updateTimer->isActive()) {
        m_updateTimer->setInterval(m_updateInterval);
    }
    qDebug() << "设置更新间隔:" << m_updateInterval << "ms";
}

void PlotManager::setAutoScale(bool autoScale)
{
    QMutexLocker locker(&m_mutex);
    m_autoScale = autoScale;
    qDebug() << "设置自动缩放:" << m_autoScale;
}

void PlotManager::setTimeRange(double rangeSeconds)
{
    QMutexLocker locker(&m_mutex);
    m_timeRange = qMax(1.0, rangeSeconds);
    qDebug() << "设置时间范围:" << m_timeRange << "秒";
}

void PlotManager::updatePlot()
{
    QMutexLocker locker(&m_mutex);

    if (!m_plotWidget || m_curves.isEmpty()) {
        return;
    }

    // 更新当前时间
    m_currentTime = getCurrentTimestamp();

    // 更新每条曲线的数据
    for (auto &curve : m_curves) {
        if (curve.graph && curve.enabled && !curve.timeData.isEmpty()) {
            curve.graph->setData(curve.timeData, curve.valueData);
        }
    }

    // 更新坐标轴范围
    updateAxisRanges();

    // 重绘图表
    m_plotWidget->replot();
}

void PlotManager::initializePlot()
{
    if (!m_plotWidget) {
        return;
    }

    // 设置基本属性
    m_plotWidget->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom | QCP::iSelectPlottables);

    // 设置坐标轴标签
    m_plotWidget->xAxis->setLabel("时间 (秒)");
    m_plotWidget->yAxis->setLabel("数值");

    // 设置网格
    m_plotWidget->xAxis->grid()->setVisible(true);
    m_plotWidget->yAxis->grid()->setVisible(true);
    m_plotWidget->xAxis->grid()->setPen(QPen(QColor(130, 130, 130), 0, Qt::DotLine));
    m_plotWidget->yAxis->grid()->setPen(QPen(QColor(130, 130, 130), 0, Qt::DotLine));

    // 设置背景色
    m_plotWidget->setBackground(QBrush(QColor(240, 240, 240)));

    // 启用图例
    m_plotWidget->legend->setVisible(true);
    m_plotWidget->legend->setBrush(QBrush(QColor(255, 255, 255, 200)));
    m_plotWidget->legend->setBorderPen(QPen(QColor(0, 0, 0)));

    qDebug() << "绘图控件初始化完成";
}

QColor PlotManager::getNextColor()
{
    QColor color = m_colorPalette[m_colorIndex % m_colorPalette.size()];
    m_colorIndex++;
    return color;
}

void PlotManager::updateAxisRanges()
{
    if (!m_autoScale || !m_plotWidget) {
        return;
    }

    // 计算时间范围
    double maxTime = m_currentTime;
    double minTime = maxTime - m_timeRange;

    // 计算数值范围
    double minValue = std::numeric_limits<double>::max();
    double maxValue = std::numeric_limits<double>::lowest();
    bool hasData = false;

    for (const auto &curve : m_curves) {
        if (curve.enabled && !curve.valueData.isEmpty()) {
            // 只考虑时间范围内的数据
            for (int i = 0; i < curve.timeData.size(); ++i) {
                if (curve.timeData[i] >= minTime) {
                    minValue = qMin(minValue, curve.valueData[i]);
                    maxValue = qMax(maxValue, curve.valueData[i]);
                    hasData = true;
                }
            }
        }
    }

    // 设置X轴范围
    m_plotWidget->xAxis->setRange(minTime, maxTime);

    // 设置Y轴范围
    if (hasData) {
        double margin = (maxValue - minValue) * 0.1;
        if (margin == 0) margin = 1.0;
        m_plotWidget->yAxis->setRange(minValue - margin, maxValue + margin);
    }
}

double PlotManager::getCurrentTimestamp()
{
    if (m_startTime.isNull()) {
        m_startTime = QDateTime::currentDateTime();
        return 0.0;
    }

    return m_startTime.msecsTo(QDateTime::currentDateTime()) / 1000.0;
}

bool PlotManager::exportToCSV(const QString &filePath)
{
    QMutexLocker locker(&m_mutex);

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        emit exportError("无法创建CSV文件: " + filePath);
        return false;
    }

    QTextStream stream(&file);

    // 写入表头
    QStringList headers;
    headers << "时间(秒)";
    for (const auto &curve : m_curves) {
        if (curve.enabled) {
            headers << curve.name;
        }
    }
    stream << headers.join(",") << "\n";

    // 找到最大数据点数
    int maxDataPoints = 0;
    for (const auto &curve : m_curves) {
        if (curve.enabled) {
            maxDataPoints = qMax(maxDataPoints, curve.timeData.size());
        }
    }

    // 写入数据
    for (int i = 0; i < maxDataPoints; ++i) {
        QStringList row;

        // 时间列
        double timeValue = 0.0;
        for (const auto &curve : m_curves) {
            if (curve.enabled && i < curve.timeData.size()) {
                timeValue = curve.timeData[i];
                break;
            }
        }
        row << QString::number(timeValue, 'f', 3);

        // 数据列
        for (const auto &curve : m_curves) {
            if (curve.enabled) {
                if (i < curve.valueData.size()) {
                    row << QString::number(curve.valueData[i], 'f', 2);
                } else {
                    row << "";
                }
            }
        }

        stream << row.join(",") << "\n";
    }

    file.close();
    emit dataExported(filePath);
    qDebug() << "数据导出到CSV文件:" << filePath;
    return true;
}

bool PlotManager::exportToPNG(const QString &filePath, int width, int height)
{
    QMutexLocker locker(&m_mutex);

    if (!m_plotWidget) {
        emit exportError("绘图控件未初始化");
        return false;
    }

    bool success = m_plotWidget->savePng(filePath, width, height);
    if (success) {
        emit dataExported(filePath);
        qDebug() << "图表导出到PNG文件:" << filePath;
    } else {
        emit exportError("无法保存PNG文件: " + filePath);
    }

    return success;
}

int PlotManager::getTotalDataPoints() const
{
    QMutexLocker locker(&m_mutex);
    int total = 0;
    for (const auto &curve : m_curves) {
        total += curve.timeData.size();
    }
    return total;
}

QMap<QString, int> PlotManager::getCurveDataCounts() const
{
    QMutexLocker locker(&m_mutex);
    QMap<QString, int> counts;
    for (const auto &curve : m_curves) {
        counts[curve.name] = curve.timeData.size();
    }
    return counts;
}
