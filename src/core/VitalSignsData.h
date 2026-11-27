#pragma once

#include <vector>

#include "TlvTypes.h"

class VitalSignsData
{
public:
  void update(const VitalSignsDemo_OutputStats &vitalSignsStats,
              const std::vector<cmplx16ReIm_t> &rangeProfileCplx);

  float BreathingRate_Out = 0.0f;
  float heartRate_Out = 0.0f;
  bool flag_Breathing = false;
  bool flag_HeartRate = false;

private:
  static constexpr size_t HEART_RATE_EST_MEDIAN_FLT_SIZE = 200;
  static constexpr float THRESH_HEART_CM = 0.25f;
  static constexpr float THRESH_BREATH_CM = 1.0f;
  static constexpr float THRESH_DIFF_EST = 20.0f;
  static constexpr float ALPHA_HEARTRATE_CM = 0.2f;
  static constexpr float ALPHA_RCS = 0.2f;
  static constexpr float thresh_breath = 10.0f;
  static constexpr float thresh_heart = 0.1f;
  static constexpr float RCS_thresh = 500.0f;

  float outHeartNew_CM = 0.0f;
  float maxRCS_updated = 0.0f;
  std::vector<float> heartRateBuffer;
  size_t localCount = 0;
};
