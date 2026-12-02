#pragma once

// Copy this file to secrets.h. Use the broker's LAN address, with no mqtt:// prefix.
namespace config {
constexpr char wifiSsid[] = "";
constexpr char wifiPassword[] = "";
constexpr char mqttHost[] = "192.168.1.10";
constexpr unsigned mqttPort = 1883;
constexpr char mqttUser[] = "";
constexpr char mqttPassword[] = "";
constexpr char mqttTopic[] = "home/pixel/status/v1";
constexpr unsigned backlightPercent = 45;
}
