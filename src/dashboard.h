#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>

namespace home_pixel {

constexpr int width = 172;
constexpr int height = 320;
constexpr std::size_t roomCount = 4;
constexpr std::size_t windowListLimit = 12;
constexpr std::size_t labelLength = 10;
constexpr std::uint32_t staleAfterMs = 35000;

enum class Theme : uint8_t { NightShift, PocketHouse, ExitArcade };
enum class Connection : uint8_t { Wifi, Broker, Waiting, Live, Stale };

struct Room {
    char name[labelLength + 1] = {};
    float temperature = 0;
    bool available = false;
    std::optional<float> coldBelowCelsius;
};

struct OpenWindow {
    char name[labelLength + 1] = {};
    int minutes = 0;
};

struct Snapshot {
    Room rooms[roomCount];
    OpenWindow windows[windowListLimit];
    int windowsOpen = 0;
    int windowsUnknown = 0;
    int windowsListed = 0;
    int overdue = 0;
    int lightsOn = 0;
    int lightsUnknown = 0;
    bool winterKnown = false;
    bool winter = false;
    char unit = 'C';
};

// The buffer can be a whole frame or just a horizontal strip.
struct Canvas {
    uint16_t *pixels;
    int firstRow;
    int rows;

    void fill(int x, int y, int w, int h, uint16_t color) const;
};

bool hasRotatingWindows(const Snapshot &snapshot);

void drawDashboard(Canvas canvas, Theme theme, Connection connection,
                   const Snapshot &snapshot, unsigned windowIndex);

}  // namespace home_pixel
