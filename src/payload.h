#pragma once

#include "dashboard.h"

namespace home_pixel {

constexpr std::size_t mqttBufferBytes = 1024;

bool parseSnapshot(const uint8_t *payload, std::size_t length, Snapshot &snapshot);

}
