#pragma once

#include <cstdint>
#include <vector>

#include "TlvTypes.h"

enum class Firmware { OutOfBox, VitalSigns };

class DataParser {
public:
    void setFirmware(Firmware firmware) { firmware_ = firmware; }

    std::vector<Frame> parse(std::vector<uint8_t>& buffer);

private:
    static constexpr uint32_t kMaxPacketLen = 1u << 20; // 1 MiB

    static size_t nextPacketLength(std::vector<uint8_t>& buffer);
    bool decodeFrame(const uint8_t* data, uint32_t len, Frame& outFrame) const;

    Firmware firmware_ = Firmware::OutOfBox;
};