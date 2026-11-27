#pragma once

#include <array>
#include <cstdint>
#include <vector>

// TI mmWave SDK 3.6.2
// mmw_output.h

// little-endian
// header.magicWord[0] = 0x0102;
// header.magicWord[1] = 0x0304;
// header.magicWord[2] = 0x0506;
// header.magicWord[3] = 0x0708;
static constexpr std::array<uint8_t, 8> kMagicWord = {0x02, 0x01, 0x04, 0x03,
                                                      0x06, 0x05, 0x08, 0x07};

enum class MmwDemo_output_message_type : uint32_t {
  MMWDEMO_OUTPUT_MSG_DETECTED_POINTS = 1,
  MMWDEMO_OUTPUT_MSG_RANGE_PROFILE,
  MMWDEMO_OUTPUT_MSG_NOISE_PROFILE,
  MMWDEMO_OUTPUT_MSG_AZIMUT_STATIC_HEAT_MAP,
  MMWDEMO_OUTPUT_MSG_RANGE_DOPPLER_HEAT_MAP,
  MMWDEMO_OUTPUT_MSG_STATS,
  MMWDEMO_OUTPUT_MSG_DETECTED_POINTS_SIDE_INFO,
  MMWDEMO_OUTPUT_MSG_AZIMUT_ELEVATION_STATIC_HEAT_MAP,
  MMWDEMO_OUTPUT_MSG_TEMPERATURE_STATS,
  MMWDEMO_OUTPUT_MSG_MAX
};

#pragma pack(push, 1)

struct MmwDemo_output_message_header {
  uint16_t magicWord[4];
  uint32_t version;
  uint32_t totalPacketLen;
  uint32_t platform;
  uint32_t frameNumber;
  uint32_t timeCpuCycles;
  uint32_t numDetectedObj;
  uint32_t numTLVs;
  uint32_t subFrameNumber;
};

struct MmwDemo_output_message_tl {
  uint32_t type;
  uint32_t length;
};

struct DetectedPoint {
  float x;
  float y;
  float z;
  float velocity;
};

struct PointSideInfo {
  int16_t snr;
  int16_t noise;
};

struct MmwDemo_output_message_stats {
  uint32_t interFrameProcessingTime;
  uint32_t transmitOutputTime;
  uint32_t interFrameProcessingMargin;
  uint32_t interChirpProcessingMargin;
  uint32_t activeFrameCPULoad;
  uint32_t interFrameCPULoad;
};

struct RfTempData {
  uint32_t time;
  int16_t tmpRx0Sens;
  int16_t tmpRx1Sens;
  int16_t tmpRx2Sens;
  int16_t tmpRx3Sens;
  int16_t tmpTx0Sens;
  int16_t tmpTx1Sens;
  int16_t tmpTx2Sens;
  int16_t tmpPmSens;
  int16_t tmpDig0Sens;
  int16_t tmpDig1Sens;
};

struct MmwDemo_output_message_temperature_stats {
  int32_t tempReportValid;
  RfTempData temperatureReport;
};

// Vital Signs firmware mmw_output.h
typedef struct VitalSignsDemo_OutputStats_t
{
    uint16_t rangeBinIndexMax;     // 1
    uint16_t rangeBinIndexPhase;   // 1
    float maxVal;                  //2
    uint32_t processingCyclesOut;  //3
    uint16_t rangeBinStartIndex;   //4
    uint16_t rangeBinEndIndex;     //4
    float unwrapPhasePeak_mm;           // 5
    float outputFilterBreathOut;        // 6
    float outputFilterHeartOut;         // 7
    float heartRateEst_FFT;             // 8
    float heartRateEst_FFT_4Hz;         // 9
    float heartRateEst_xCorr;           // 10
    float heartRateEst_peakCount_filtered;  // 11
    float breathingRateEst_FFT;          // 12
    float breathingRateEst_xCorr;        // 13
    float breathingRateEst_peakCount;    // 14
    float confidenceMetricBreathOut;        // 15
    float confidenceMetricBreathOut_xCorr;  // 16
    float confidenceMetricHeartOut;         // 17
    float confidenceMetricHeartOut_4Hz;     // 18
    float confidenceMetricHeartOut_xCorr;   // 19
    float sumEnergyBreathWfm;               // 20
    float sumEnergyHeartWfm;                // 21
    float motionDetectedFlag;               // 22
    float breathingRateEst_harmonicEnergy;  // 23
    float heartRateEst_harmonicEnergy;      // 24
    float reserved7;  //25
    float reserved8;  //26
    float reserved9;  //27
    float reserved10;  //28
    float reserved11;  //29
    float reserved12;  //30
    float reserved13;  //31
    float reserved14;  //32
} VitalSignsDemo_OutputStats;

typedef struct
{
    int16_t real;
    int16_t imag;
} cmplx16ReIm_t;

#pragma pack(pop)

struct Frame {
  MmwDemo_output_message_header header{};
  std::vector<DetectedPoint> points;
  std::vector<PointSideInfo> pointSideInfo;
  std::vector<uint16_t> rangeProfile;
  std::vector<uint16_t> noiseProfile;
  std::vector<uint16_t> rangeDopplerHeatMap;
  MmwDemo_output_message_stats stats{};
  MmwDemo_output_message_temperature_stats temperatureStats{};

  VitalSignsDemo_OutputStats vitalSignsStats{};
  std::vector<cmplx16ReIm_t> rangeProfileCplx;

  std::vector<uint8_t> rawBytes;
};