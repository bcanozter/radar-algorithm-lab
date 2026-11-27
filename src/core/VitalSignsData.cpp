#include "VitalSignsData.h"

#include <algorithm>
#include <cmath>

void VitalSignsData::update(
    const VitalSignsDemo_OutputStats &vitalSignsStats,
    const std::vector<cmplx16ReIm_t> &rangeProfileCplx)
{
  float maxRCS = 0.0f;
  for (const cmplx16ReIm_t &rangeBin : rangeProfileCplx)
  {
    const float real = rangeBin.real;
    const float imag = rangeBin.imag;
    maxRCS = std::max(maxRCS, std::sqrt(real * real + imag * imag));
  }
  maxRCS_updated = ALPHA_RCS * maxRCS + (1 - ALPHA_RCS) * maxRCS_updated;

  const float outHeartPrev_CM = outHeartNew_CM;
  outHeartNew_CM = ALPHA_HEARTRATE_CM * vitalSignsStats.confidenceMetricHeartOut +
                   (1 - ALPHA_HEARTRATE_CM) * outHeartPrev_CM;
  const float diffEst_heartRate =
      std::abs(vitalSignsStats.heartRateEst_FFT -
               vitalSignsStats.heartRateEst_peakCount_filtered);

  float heartRateEstDisplay;
  if (outHeartNew_CM > THRESH_HEART_CM || diffEst_heartRate < THRESH_DIFF_EST)
  {
    heartRateEstDisplay = vitalSignsStats.heartRateEst_FFT;
  }
  else
  {
    heartRateEstDisplay = vitalSignsStats.heartRateEst_peakCount_filtered;
  }

  if (heartRateBuffer.size() < HEART_RATE_EST_MEDIAN_FLT_SIZE)
  {
    heartRateBuffer.push_back(heartRateEstDisplay);
  }
  else
  {
    heartRateBuffer[localCount % HEART_RATE_EST_MEDIAN_FLT_SIZE] =
        heartRateEstDisplay;
  }
  localCount++;

  std::vector<float> heartRateBufferSort = heartRateBuffer;
  std::sort(heartRateBufferSort.begin(), heartRateBufferSort.end());
  const float heartRate_OutMedian =
      heartRateBufferSort[heartRateBufferSort.size() / 2];
  heartRate_Out = heartRate_OutMedian;

  flag_Breathing = !(vitalSignsStats.sumEnergyBreathWfm < thresh_breath ||
                     maxRCS_updated < RCS_thresh ||
                     vitalSignsStats.confidenceMetricBreathOut_xCorr <= 0.002f);
  if (!flag_Breathing)
  {
    BreathingRate_Out = 0.0f;
  }
  else if (vitalSignsStats.confidenceMetricBreathOut > THRESH_BREATH_CM)
  {
    BreathingRate_Out = vitalSignsStats.breathingRateEst_FFT;
  }
  else
  {
    BreathingRate_Out = vitalSignsStats.breathingRateEst_peakCount;
  }

  flag_HeartRate = !(vitalSignsStats.sumEnergyHeartWfm < thresh_heart ||
                     maxRCS_updated < RCS_thresh);
  if (!flag_HeartRate)
  {
    heartRate_Out = 0.0f;
  }
}
