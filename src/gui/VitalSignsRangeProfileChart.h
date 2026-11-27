#pragma once

#include <QWidget>
#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>

#include <vector>

#include "../core/TlvTypes.h"

class VitalSignsRangeProfileChart : public QWidget {
  Q_OBJECT
public:
  explicit VitalSignsRangeProfileChart(QWidget *parent = nullptr);

  void setRangeBinSize(double rangeBinSize_meters);
  void updateRangeProfile(const std::vector<cmplx16ReIm_t> &rangeProfileCplx,
                          const VitalSignsDemo_OutputStats &vitalSignsStats);

private:
  QLineSeries *series_;
  QValueAxis *axisX_;
  QValueAxis *axisY_;
  double rangeBinSize_meters_ = 0.0;
};
