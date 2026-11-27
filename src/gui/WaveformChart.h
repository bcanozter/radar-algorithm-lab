#pragma once

#include <QList>
#include <QWidget>
#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>

class WaveformChart : public QWidget {
  Q_OBJECT
public:
  WaveformChart(const QString &title, const QString &yAxisTitle,
                QWidget *parent = nullptr);

  void appendSample(float value);

private:
  static constexpr int NUM_PTS_DISTANCE_TIME_PLOT = 256;

  QLineSeries *series_;
  QValueAxis *axisY_;
  QList<float> samples_;
};
