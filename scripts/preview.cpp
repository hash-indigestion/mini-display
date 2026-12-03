#include "dashboard.h"

#include <array>
#include <cstdio>
#include <cstring>
#include <string>

using namespace home_pixel;

int main(int argc, char **argv) {
    if (argc != 2) return 1;
    const char *names[] = {"Living", "Kitchen", "Bedroom", "Office"};
    const float temperatures[] = {20.5, 20.0, 20.2, 21.0};
    Snapshot base{};
    for (std::size_t i = 0; i < roomCount; ++i) {
        std::strcpy(base.rooms[i].name, names[i]);
        base.rooms[i].temperature = temperatures[i];
        base.rooms[i].available = true;
    }
    base.winterKnown = true;
    base.winter = true;

    const char *themes[] = {"night", "pocket", "arcade"};
    const char *scenarios[] = {
        "winter", "fresh", "cold", "night-setback", "leaving", "clear", "partial", "offline"
    };
    std::array<uint16_t, width * height> pixels{};
    for (unsigned theme = 0; theme < 3; ++theme) {
        for (const std::string scenario : scenarios) {
            Snapshot state = base;
            Connection connection = Connection::Live;
            if (scenario == "winter") {
                std::strcpy(state.windows[0].name, "Kitchen");
                std::strcpy(state.windows[1].name, "Office");
                state.windows[0].minutes = 16;
                state.windows[1].minutes = 3;
                std::strcpy(state.windows[2].name, "Living");
                state.windows[2].minutes = 1;
                state.windowsOpen = 3;
                state.windowsListed = 3;
                state.rooms[2].temperature = 16.8f;
                state.lightsOn = 3;
                state.overdue = 1;
            } else if (scenario == "fresh") {
                std::strcpy(state.windows[0].name, "Kitchen");
                state.windows[0].minutes = 2;
                state.windowsOpen = 1;
                state.windowsListed = 1;
                state.lightsOn = 3;
            } else if (scenario == "cold") {
                state.rooms[2].temperature = 16.8f;
                state.lightsOn = 3;
            } else if (scenario == "night-setback") {
                state.rooms[2].temperature = 16.0f;
                state.rooms[2].coldBelowCelsius = 16.0f;
            } else if (scenario == "leaving") {
                state.lightsOn = 3;
                state.winter = false;
            } else if (scenario == "partial") {
                state.windowsUnknown = 1;
                state.lightsUnknown = 1;
                state.rooms[2].available = false;
            } else if (scenario == "offline") {
                connection = Connection::Stale;
            }
            const unsigned frames = hasRotatingWindows(state) ? 2 : 1;
            for (unsigned frame = 0; frame < frames; ++frame) {
                drawDashboard({pixels.data(), 0, height}, static_cast<Theme>(theme),
                              connection, state, frame);
                const std::string filename = std::string(argv[1]) + "/" + themes[theme] +
                    "-" + scenario + (frame == 0 ? "" : "-2") + ".ppm";
                auto *file = std::fopen(filename.c_str(), "wb");
                if (!file) return 1;
                std::fprintf(file, "P6\n%d %d\n255\n", width, height);
                for (auto pixel : pixels) {
                    const unsigned char color[] = {
                        static_cast<unsigned char>(((pixel >> 11) & 31) * 255 / 31),
                        static_cast<unsigned char>(((pixel >> 5) & 63) * 255 / 63),
                        static_cast<unsigned char>((pixel & 31) * 255 / 31),
                    };
                    std::fwrite(color, 1, sizeof(color), file);
                }
                std::fclose(file);
            }
        }
    }
}
