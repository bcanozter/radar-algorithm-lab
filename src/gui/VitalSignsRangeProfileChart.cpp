#include "VitalSignsRangeProfileChart.h"

#include <QChartView>
#include <QPainter>
#include <QVBoxLayout>
#include <QtCharts/QChart>

#include <algorithm>
#include <cmath>

VitalSignsRangeProfileChart::VitalSignsRangeProfileChart(QWidget *parent)
    : QWidget(parent) {
  series_ = new QLineSeries();

  auto *chart = new QChart();
  chart->addSeries(series_);
  chart->legend()->hide();
  chart->setAnimationOptions(QChart::NoAnimation);
  chart->setTitle(tr("Range Profile"));

  axisX_ = new QValueAxis();
  axisX_->setTitleText(tr("Range (m)"));
  axisX_->setLabelFormat("%.2f");
  chart->addAxis(axisX_, Qt::AlignBottom);
  series_->attachAxis(axisX_);

  axisY_ = new QValueAxis();
  axisY_->setTitleText(tr("Magnitude (a.u.)"));
  chart->addAxis(axisY_, Qt::AlignLeft);
  series_->attachAxis(axisY_);

  auto *chartView = new QChartView(chart, this);
  chartView->setRenderHint(QPainter::Antialiasing);

  auto *layout = new QVBoxLayout(this);
  layout->setContentsMargins(0, 0, 0, 0);
  layout->addWidget(chartView);
}

void VitalSignsRangeProfileChart::setRangeBinSize(double rangeBinSize_meters) {
  if (rangeBinSize_meters <= 0.0) {
    return;
  }
  rangeBinSize_meters_ = rangeBinSize_meters;
}

void VitalSignsRangeProfileChart::updateRangeProfile(
    const std::vector<cmplx16ReIm_t> &rangeProfileCplx,
    const VitalSignsDemo_OutputStats &vitalSignsStats) {
  if (rangeProfileCplx.empty() || rangeBinSize_meters_ <= 0.0) {
    return;
  }

  QList<QPointF> points;
  points.reserve(rangeProfileCplx.size());
  double maxRCS = 0.0;
  for (size_t indexRangeBin = 0; indexRangeBin < rangeProfileCplx.size();
       ++indexRangeBin) {
    const double real = rangeProfileCplx[indexRangeBin].real;
    const double imag = rangeProfileCplx[indexRangeBin].imag;
    const double xRangePlot =
        (vitalSignsStats.rangeBinStartIndex + indexRangeBin) *
        rangeBinSize_meters_;
    const double yRangePlot = std::sqrt(real * real + imag * imag);
    points.append(QPointF(xRangePlot, yRangePlot));
    maxRCS = std::max(maxRCS, yRangePlot);
  }
  series_->replace(points);

  axisX_->setRange(points.first().x(), points.last().x());
  axisY_->setRange(0.0, std::max(1.0, maxRCS * 1.1));
}
