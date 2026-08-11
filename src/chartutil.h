#pragma once

#include <QtCharts/QChart>
#include <QtCharts/QLineSeries>
#include <QtCharts/QPieSeries>
#include <QtCharts/QDateTimeAxis>
#include <QtCharts/QValueAxis>
#include <QVector>
#include <QDateTime>
#include "theme.h"

inline void applyChartTheme(QChart *chart)
{
    if (Theme::isDark()) {
        chart->setTheme(QChart::ChartThemeDark);
        chart->setBackgroundBrush(QBrush(QColor(0x1a, 0x1d, 0x21)));
    } else {
        chart->setTheme(QChart::ChartThemeLight);
        chart->setBackgroundBrush(QBrush(QColor(0xfa, 0xfb, 0xfc)));
    }
    chart->setAnimationOptions(QChart::SeriesAnimations);
}

inline QChart *makeLineChart(const QString &title,
                             const QVector<qint64> &times,
                             const QStringList &names,
                             const QVector<QVector<double>> &series,
                             const QString &xTitle = QStringLiteral("日期"),
                             const QString &yTitle = QStringLiteral("数量"),
                             const QString &xFormat = QStringLiteral("MM-dd"),
                             double fixedMaxY = -1)
{
    auto *chart = new QChart;
    chart->setTitle(title);
    applyChartTheme(chart);
    for (int s = 0; s < names.size() && s < series.size(); ++s) {
        auto *line = new QLineSeries;
        line->setName(names[s]);
        for (int i = 0; i < times.size() && i < series[s].size(); ++i)
            line->append(times[i], series[s][i]);
        chart->addSeries(line);
    }

    auto *axisX = new QDateTimeAxis;
    axisX->setFormat(xFormat);
    axisX->setTitleText(xTitle);
    chart->addAxis(axisX, Qt::AlignBottom);

    auto *axisY = new QValueAxis;
    axisY->setTitleText(yTitle);
    chart->addAxis(axisY, Qt::AlignLeft);

    double maxY = fixedMaxY > 0 ? fixedMaxY : 1;
    if (fixedMaxY <= 0) {
        for (const QVector<double> &v : series)
            for (double x : v)
                maxY = qMax(maxY, x);
    }
    axisY->setRange(0, maxY * (fixedMaxY > 0 ? 1.0 : 1.1));
    if (!times.isEmpty())
        axisX->setRange(QDateTime::fromMSecsSinceEpoch(times.first()),
                        QDateTime::fromMSecsSinceEpoch(times.last()));

    for (QAbstractSeries *s : chart->series()) {
        s->attachAxis(axisX);
        s->attachAxis(axisY);
    }

    chart->legend()->setVisible(true);
    chart->legend()->setAlignment(Qt::AlignBottom);
    return chart;
}

inline QChart *makePieChart(const QString &title, const QStringList &names, const QVector<double> &values)
{
    auto *chart = new QChart;
    chart->setTitle(title);
    applyChartTheme(chart);

    auto *series = new QPieSeries;
    double total = 0;
    for (double v : values)
        total += v;
    for (int i = 0; i < names.size() && i < values.size(); ++i) {
        if (values[i] <= 0)
            continue;
        QPieSlice *slice = series->append(names[i], values[i]);
        if (total > 0) {
            slice->setLabelVisible(true);
            slice->setLabel(QStringLiteral("%1 %2%").arg(names[i]).arg(values[i] / total * 100, 0, 'f', 0));
        }
    }
    series->setPieSize(0.7);
    series->setHoleSize(0.35);
    chart->addSeries(series);

    chart->legend()->setVisible(true);
    chart->legend()->setAlignment(Qt::AlignRight);
    return chart;
}
