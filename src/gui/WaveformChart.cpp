#include "WaveformChart.h"

#include <QChartView>
#include <QPainter>
#include <QVBoxLayout>
#include <QtCharts/QChart>

#include <algorithm>

WaveformChart::WaveformChart(const QString &title, const QString &yAxisTitle,
                             QWidget *parent)
    : QWidget(parent) {
  series_ = new QLineSeries();

  auto *chart = new QChart();
  chart->addSeries(series_);
  chart->legend()->hide();
  chart->setAnimationOptions(QChart::NoAnimation);
  chart->setTitle(title);

  auto *axisX = new QValueAxis();
  axisX->setLabelFormat("%d");
  axisX->setRange(0, NUM_PTS_DISTANCE_TIME_PLOT - 1);
  chart->addAxis(axisX, Qt::AlignBottom);
  series_->attachAxis(axisX);

  axisY_ = new QValueAxis();
  axisY_->setTitleText(yAxisTitle);
  chart->addAxis(axisY_, Qt::AlignLeft);
  series_->attachAxis(axisY_);

  auto *chartView = new QChartView(chart, this);
  chartView->setRenderHint(QPainter::Antialiasing);

  auto *layout = new QVBoxLayout(this);
  layout->setContentsMargins(0, 0, 0, 0);
  layout->addWidget(chartView);
}

void WaveformChart::appendSample(float value) {
  samples_.append(value);
  if (samples_.size() > NUM_PTS_DISTANCE_TIME_PLOT) {
    samples_.removeFirst();
  }

  QList<QPointF> points;
  points.reserve(samples_.size());
  float minValue = samples_[0];
  float maxValue = samples_[0];
  for (int i = 0; i < samples_.size(); ++i) {
    points.append(QPointF(i, samples_[i]));
    minValue = std::min(minValue, samples_[i]);
    maxValue = std::max(maxValue, samples_[i]);
  }
  series_->replace(points);

  const double margin = std::max(1e-3, (maxValue - minValue) * 0.1);
  axisY_->setRange(minValue - margin, maxValue + margin);
}
