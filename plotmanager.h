#ifndef PLOTMANAGER_H
#define PLOTMANAGER_H

#include <QObject>
#include <QTimer>
#include <QMutex>
#include <QMap>
#include <QVector>
#include <QColor>
#include <QDateTime>
#include "qcustomplot.h"
#include "dataframeparser.h"

/**
 * @brief 绘图数据点结构
 */
struct PlotDataPoint {
    double timestamp;       // 时间戳（秒）
    double value;          // 数值
};

/**
 * @brief 绘图曲线信息
 */
struct PlotCurve {
    QString name;                           // 曲线名称
    QCPGraph *graph;                        // QCustomPlot图形对象
    QVector<double> timeData;               // 时间数据
    QVector<double> valueData;              // 数值数据
    QColor color;                           // 曲线颜色
    bool enabled;                           // 是否启用绘图
    double minValue;                        // 最小值
    double maxValue;                        // 最大值
};

/**
 * @brief 实时绘图管理类
 * 基于QCustomPlot实现多曲线实时数据绘图
 * 支持自动缩放、数据导出、绘图控制等功能
 */
class PlotManager : public QObject
{
    Q_OBJECT

public:
    explicit PlotManager(QCustomPlot *plotWidget, QObject *parent = nullptr);
    ~PlotManager();

    // 绘图控制
    void startPlotting();
    void pausePlotting();
    void stopPlotting();
    void clearPlotData();
    bool isPlotting() const;
    bool isPaused() const;
    
    // 曲线管理
    void addCurve(const QString &name, const QColor &color = QColor());
    void removeCurve(const QString &name);
    void setCurveEnabled(const QString &name, bool enabled);
    bool isCurveEnabled(const QString &name) const;
    QStringList getCurveNames() const;
    
    // 数据添加
    void addDataPoint(const QString &curveName, double value);
    void addDataPoints(const QMap<QString, double> &dataPoints);
    
    // 配置设置
    void setMaxDataPoints(int maxPoints);
    void setUpdateInterval(int intervalMs);
    void setAutoScale(bool autoScale);
    void setTimeRange(double rangeSeconds);
    
    // 数据导出
    bool exportToCSV(const QString &filePath);
    bool exportToPNG(const QString &filePath, int width = 800, int height = 600);
    
    // 统计信息
    int getTotalDataPoints() const;
    QMap<QString, int> getCurveDataCounts() const;

public slots:
    void onDataReceived(const QList<ParsedDataField> &fields);

signals:
    void plottingStarted();
    void plottingPaused();
    void plottingStopped();
    void dataExported(const QString &filePath);
    void exportError(const QString &error);

private slots:
    void updatePlot();

private:
    QCustomPlot *m_plotWidget;              // 绘图控件
    QTimer *m_updateTimer;                  // 更新定时器
    QMap<QString, PlotCurve> m_curves;      // 曲线映射
    
    // 配置参数
    int m_maxDataPoints;                    // 最大数据点数
    int m_updateInterval;                   // 更新间隔(ms)
    bool m_autoScale;                       // 自动缩放
    double m_timeRange;                     // 时间范围(秒)
    bool m_isPlotting;                      // 是否正在绘图
    bool m_isPaused;                        // 是否暂停状态
    
    // 时间管理
    QDateTime m_startTime;                  // 开始时间
    double m_currentTime;                   // 当前时间(秒)
    
    // 线程安全
    mutable QMutex m_mutex;
    
    // 私有方法
    void initializePlot();
    QColor getNextColor();
    void updateAxisRanges();
    void removeOldData();
    double getCurrentTimestamp();
    
    // 颜色管理
    QList<QColor> m_colorPalette;
    int m_colorIndex;
};

#endif // PLOTMANAGER_H
