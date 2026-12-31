#pragma once
#include "drivers/net/Common.hpp"
#include "drivers/net/Net_Device.hpp"

namespace NET {
    void receive_ICMP(Net_Device *dev, const uint8_t *frame, uint16_t len);
}
