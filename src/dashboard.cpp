#include "dashboard.h"

#include <algorithm>
#include <cstdio>

namespace home_pixel {

void Canvas::fill(int x, int y, int w, int h, uint16_t color) const {
    const int left = std::max(0, x);
    const int right = std::min(width, x + w);
    const int top = std::max(y, firstRow);
    const int bottom = std::min(y + h, firstRow + rows);
    if (left >= right || top >= bottom) return;
    for (int row = top; row < bottom; ++row) {
        uint16_t *start = pixels + (row - firstRow) * width + left;
        std::fill_n(start, right - left, color);
    }
}

namespace {

constexpr uint16_t rgb(unsigned hex) {
    return ((hex >> 8) & 0xF800) | ((hex >> 5) & 0x07E0) | ((hex >> 3) & 0x001F);
}

struct Palette {
    uint16_t background, surface, border, ink, muted, accent;
    uint16_t lightsSurface, lightsInk, coldSurface, coldInk;
    uint16_t windowSurface, windowInk, urgentSurface, urgentInk;
};

constexpr Palette night{
    rgb(0x101324), rgb(0x202742), rgb(0x3B4567), rgb(0xF5F1FF), rgb(0xBFC8E7), rgb(0xBFB8FF),
    rgb(0x3F3324), rgb(0xFFE599), rgb(0x232E4D), rgb(0xBDE9FF),
    rgb(0x3A3030), rgb(0xFFDBA0), rgb(0x4F2A37), rgb(0xFFB7A8)
};
constexpr Palette pocket{
    rgb(0xF5EACF), rgb(0xFFFAE9), rgb(0xCCBE9F), rgb(0x27372C), rgb(0x575F4B), rgb(0x3C6C54),
    rgb(0xF4E0AD), rgb(0x663E1F), rgb(0xD6E4E7), rgb(0x234E62),
    rgb(0xF4DDAD), rgb(0x704018), rgb(0xF5CFBD), rgb(0x7B281F)
};
constexpr Palette arcade{
    rgb(0x171420), rgb(0x2A233C), rgb(0x514160), rgb(0xFCF4FF), rgb(0xD3C5E2), rgb(0xD2B5FF),
    rgb(0x453055), rgb(0xFFE28B), rgb(0x2D354C), rgb(0xB8F3DE),
    rgb(0x44333E), rgb(0xFFE0A6), rgb(0x512944), rgb(0xFFB8D0)
};

constexpr uint8_t alphabet[][7] = {
    {14,17,17,31,17,17,17}, {30,17,17,30,17,17,30}, {14,17,16,16,16,17,14},
    {30,17,17,17,17,17,30}, {31,16,16,30,16,16,31}, {31,16,16,30,16,16,16},
    {14,17,16,23,17,17,15}, {17,17,17,31,17,17,17}, {14,4,4,4,4,4,14},
    {7,2,2,2,18,18,12}, {17,18,20,24,20,18,17}, {16,16,16,16,16,16,31},
    {17,27,21,21,17,17,17}, {17,25,21,19,17,17,17}, {14,17,17,17,17,17,14},
    {30,17,17,30,16,16,16}, {14,17,17,17,21,18,13}, {30,17,17,30,20,18,17},
    {15,16,16,14,1,1,30}, {31,4,4,4,4,4,4}, {17,17,17,17,17,17,14},
    {17,17,17,17,17,10,4}, {17,17,17,21,21,27,17}, {17,17,10,4,10,17,17},
    {17,17,10,4,4,4,4}, {31,1,2,4,8,16,31},
};
constexpr uint8_t digits[][7] = {
    {14,17,19,21,25,17,14}, {4,12,4,4,4,4,14}, {14,17,1,2,4,8,31},
    {30,1,1,14,1,1,30}, {2,6,10,18,31,2,2}, {31,16,16,30,1,1,30},
    {14,16,16,30,17,17,14}, {31,1,2,4,8,8,8}, {14,17,17,14,17,17,14},
    {14,17,17,15,1,1,14},
};
constexpr uint8_t blank[] = {0,0,0,0,0,0,0};
constexpr uint8_t point[] = {0,0,0,0,0,24,24};
constexpr uint8_t hyphen[] = {0,0,0,31,0,0,0};
constexpr uint8_t plus[] = {0,4,4,31,4,4,0};
constexpr uint8_t slash[] = {1,1,2,4,8,16,16};
constexpr uint8_t degree[] = {6,9,9,6,0,0,0};
constexpr uint8_t greater[] = {16,8,4,2,4,8,16};
constexpr uint8_t question[] = {14,17,1,2,4,0,4};

const uint8_t *glyph(char ch) {
    if (ch >= 'a' && ch <= 'z') ch -= 'a' - 'A';
    if (ch >= 'A' && ch <= 'Z') return alphabet[ch - 'A'];
    if (ch >= '0' && ch <= '9') return digits[ch - '0'];
    switch (ch) {
        case ' ': return blank;
        case '.': return point;
        case '-': return hyphen;
        case '+': return plus;
        case '/': return slash;
        case '~': return degree;
        case '>': return greater;
        default: return question;
    }
}

int advance(char ch) {
    return ch == '.' ? 3 : 6;
}

int textWidth(const char *text, int scale) {
    int width = 0;
    for (; *text; ++text) width += advance(*text);
    return width > 0 ? (width - 1) * scale : 0;
}

void text(Canvas c, int x, int y, const char *line, uint16_t color, int scale = 1) {
    if (y + 7 * scale <= c.firstRow || y >= c.firstRow + c.rows) return;
    for (; *line; x += advance(*line) * scale, ++line) {
        const auto *pixels = glyph(*line);
        for (int row = 0; row < 7; ++row) {
            for (int col = 0; col < 5; ++col) {
                if (pixels[row] & (16 >> col)) {
                    c.fill(x + col * scale, y + row * scale, scale, scale, color);
                }
            }
        }
    }
}

constexpr uint16_t compactAlphabet[] = {
    025755, 065656, 034443, 065556, 074647, 074644, 034553, 055755, 072227,
    011152, 055655, 044447, 057755, 057775, 025552, 065644, 025573, 065655,
    034216, 072222, 055557, 055552, 055775, 055255, 055222, 071247,
};

uint16_t compactGlyph(char ch) {
    if (ch >= 'a' && ch <= 'z') ch -= 'a' - 'A';
    if (ch >= 'A' && ch <= 'Z') return compactAlphabet[ch - 'A'];
    return 0;
}

void compactText(Canvas c, int x, int y, const char *line, uint16_t color) {
    if (y + 10 <= c.firstRow || y >= c.firstRow + c.rows) return;
    for (; *line; ++line, x += 7) {
        const auto bits = compactGlyph(*line);
        for (int row = 0; row < 5; ++row) {
            for (int col = 0; col < 3; ++col) {
                if (bits & (1u << ((4 - row) * 3 + 2 - col))) {
                    c.fill(x + col * 2, y + row * 2, 2, 2, color);
                }
            }
        }
    }
}

void fittedText(Canvas c, int x, int y, int maxWidth, const char *line,
                uint16_t color, int preferred, bool alignRight = false) {
    int scale = preferred;
    while (scale > 1 && textWidth(line, scale) > maxWidth) --scale;
    const int left = alignRight ? x - textWidth(line, scale) : x;
    text(c, left, y + (preferred - scale) * 3, line, color, scale);
}

void roomLabel(Canvas c, int x, int y, int maxWidth, const char *name, uint16_t color) {
    int letters = 0;
    bool simple = true;
    for (const char *it = name; *it; ++it) {
        ++letters;
        simple = simple && (compactGlyph(*it) || *it == ' ');
    }
    if (simple && letters * 7 - 1 <= maxWidth) {
        compactText(c, x, y, name, color);
    } else {
        fittedText(c, x, y, maxWidth, name, color, 1);
    }
}

void card(Canvas c, int x, int y, int w, int h, uint16_t fill, uint16_t stroke) {
    c.fill(x + 2, y, w - 4, h, stroke);
    c.fill(x, y + 2, w, h - 4, stroke);
    c.fill(x + 1, y + 2, w - 2, h - 4, fill);
    c.fill(x + 2, y + 1, w - 4, h - 2, fill);
}

void sprite(Canvas c, int x, int y, const char *const *rows, int rowCount, int scale,
            uint16_t ink, uint16_t shade) {
    if (y + rowCount * scale <= c.firstRow || y >= c.firstRow + c.rows) return;
    for (int row = 0; row < rowCount; ++row) {
        const char *pixels = rows[row];
        for (int col = 0; pixels[col]; ++col) {
            if (pixels[col] != '.') {
                c.fill(x + col * scale, y + row * scale, scale, scale,
                       pixels[col] == '1' ? ink : shade);
            }
        }
    }
}

constexpr const char *windowIcon[] = {
    "111111111", "12..1..21", "122.1..21", "12..1..21", "111111111",
    "12..1..21", "12..1.221", "12..1..21", "111111111",
};
constexpr const char *bulbIcon[] = {
    "..1111..", ".122221.", "12222221", "12222221", ".122221.",
    "..1221..", "..1111..", "..1111..", "...11...",
};
constexpr const char *coldIcon[] = {
    "....1....", "..1.1.1..", "...111...", ".1..1..1.", "111111111",
    ".1..1..1.", "...111...", "..1.1.1..", "....1....",
};

constexpr float coldRoomMaxCelsius = 18.0f;
constexpr float coldRoomGapCelsius = 2.0f;

struct ColdRooms {
    bool marked[roomCount] = {};
    int coldest = -1;
};

ColdRooms compareRooms(const Snapshot &snapshot) {
    ColdRooms result;
    const bool fahrenheit = snapshot.unit == 'F';
    const float gap = fahrenheit ? coldRoomGapCelsius * 1.8f : coldRoomGapCelsius;
    // The MQTT snapshot rounds temperatures to tenths. Allow for float subtraction
    // around the threshold without rounding away a whole displayed increment.
    constexpr float tolerance = 0.001f;

    for (std::size_t i = 0; i < roomCount; ++i) {
        const auto &room = snapshot.rooms[i];
        if (!room.available) continue;
        const float limitCelsius = room.coldBelowCelsius.value_or(coldRoomMaxCelsius);
        const float limit = fahrenheit ? limitCelsius * 1.8f + 32.0f : limitCelsius;
        const bool belowLimit = room.coldBelowCelsius
            ? room.temperature < limit - tolerance
            : room.temperature <= limit + tolerance;
        if (!belowLimit) continue;

        float peers[roomCount - 1];
        std::size_t count = 0;
        for (std::size_t j = 0; j < roomCount; ++j) {
            if (i != j && snapshot.rooms[j].available) peers[count++] = snapshot.rooms[j].temperature;
        }
        if (count < 2) continue;
        // At most three values. A three-element sorting network keeps this
        // independent of arrival order and lets a single warm outlier drop out.
        if (peers[0] > peers[1]) std::swap(peers[0], peers[1]);
        const float midpoint = (peers[0] + peers[1]) * 0.5f;
        const float typical = count == 2 ? midpoint : std::clamp(peers[2], peers[0], peers[1]);
        if (typical - room.temperature + tolerance < gap) continue;

        result.marked[i] = true;
        if (result.coldest < 0 || room.temperature < snapshot.rooms[result.coldest].temperature) {
            result.coldest = static_cast<int>(i);
        }
    }
    return result;
}

void temperature(Canvas c, int x, int y, int scale, int maxWidth, const Room &room,
                 char unit, uint16_t ink, uint16_t muted, bool alignRight = false) {
    if (!room.available) {
        fittedText(c, x, y, maxWidth, "--", muted, scale, alignRight);
        return;
    }
    char value[12];
    const char suffix[] = {'~', unit, '\0'};
    const int suffixWidth = textWidth(suffix, 1) + 2;
    std::snprintf(value, sizeof(value), "%.1f", static_cast<double>(room.temperature));
    if (textWidth(value, scale) + suffixWidth > maxWidth) {
        std::snprintf(value, sizeof(value), "%.0f", static_cast<double>(room.temperature));
    }
    const int numberWidth = textWidth(value, scale);
    const int left = alignRight ? x - numberWidth - suffixWidth : x;
    text(c, left, y, value, ink, scale);
    text(c, left + numberWidth + 2, y + 1, suffix, ink);
}

int shownCount(int count) {
    return std::clamp(count, 0, 99);
}

void lightText(char (&line)[24], const Snapshot &snapshot) {
    if (snapshot.lightsOn > 0) {
        const char *format = snapshot.lightsOn > 99 ? "%d+ LIGHTS ON" :
            snapshot.lightsOn == 1 ? "%d LIGHT ON" : "%d LIGHTS ON";
        std::snprintf(line, sizeof(line), format, shownCount(snapshot.lightsOn));
    } else {
        std::snprintf(line, sizeof(line), "%s", snapshot.lightsUnknown ? "CHECK LIGHTS" : "LIGHTS OFF");
    }
}

void primaryCard(Canvas c, Theme theme, int height, uint16_t background, uint16_t edge) {
    card(c, 8, 9, 156, height, background, edge);
    if (theme == Theme::ExitArcade) c.fill(11, 12, 2, height - 6, edge);
}

void lightHero(Canvas c, Theme theme, const Palette &p, const Snapshot &snapshot) {
    const bool check = snapshot.lightsOn > 0 || snapshot.lightsUnknown > 0;
    const uint16_t ink = check ? p.lightsInk : p.accent;
    primaryCard(c, theme, 55, check ? p.lightsSurface : p.surface, check ? ink : p.border);
    char line[24];
    lightText(line, snapshot);
    if (!check) sprite(c, 135, 27, bulbIcon, 9, 2, ink, p.surface);
    const bool partial = snapshot.lightsOn > 0 && snapshot.lightsUnknown > 0;
    fittedText(c, 16, partial ? 21 : 30, 140, line, check ? ink : p.ink, 2);
    if (partial) text(c, 16, 44, "CHECK OTHER LIGHTS", ink);
}

void secondaryLights(Canvas c, const Palette &p, const Snapshot &snapshot, int y, int h) {
    const bool check = snapshot.lightsOn > 0 || snapshot.lightsUnknown > 0;
    const uint16_t ink = check ? p.lightsInk : p.muted;
    card(c, 8, y, 156, h, check ? p.lightsSurface : p.surface, p.border);
    sprite(c, 16, y + (h - 9) / 2, bulbIcon, 9, 1, ink, check ? ink : p.surface);
    char line[24];
    lightText(line, snapshot);
    if (snapshot.lightsOn > 0 && snapshot.lightsUnknown > 0) {
        text(c, 150, y + (h - 7) / 2, "?", ink);
    }
    if (snapshot.lightsOn == 0 && snapshot.lightsUnknown) {
        roomLabel(c, 30, y + (h - 10) / 2, 128, line, ink);
    } else {
        fittedText(c, 30, y + (h - 14) / 2, snapshot.lightsUnknown ? 116 : 130, line, ink, 2);
    }
}

void windowHero(Canvas c, Theme theme, const Palette &p, const Snapshot &snapshot, unsigned index) {
    const bool urgent = snapshot.overdue > 0;
    const uint16_t ink = urgent ? p.urgentInk : p.windowInk;
    const uint16_t background = urgent ? p.urgentSurface : p.windowSurface;
    primaryCard(c, theme, 104, background, ink);
    const auto &longest = snapshot.windows[0];
    text(c, 16, 20, urgent ? "CLOSE WINDOW" : "WINDOW OPEN", ink, 2);
    fittedText(c, 16, 45, 141, longest.name, ink, 3);

    char duration[20];
    if (longest.minutes == 0) {
        std::snprintf(duration, sizeof(duration), "JUST NOW");
    } else if (longest.minutes < 60) {
        std::snprintf(duration, sizeof(duration), "%d MIN", std::clamp(longest.minutes, 1, 59));
    } else if (longest.minutes < 1440) {
        std::snprintf(duration, sizeof(duration), "%d HR", std::clamp(longest.minutes / 60, 1, 23));
    } else {
        std::snprintf(duration, sizeof(duration), "%d DAYS", std::clamp(longest.minutes / 1440, 1, 999));
        if (longest.minutes < 2880) std::snprintf(duration, sizeof(duration), "1 DAY");
    }
    fittedText(c, 16, 76, 116, duration, ink, 2);
    sprite(c, 138, 73, windowIcon, 9, 2, ink, background);

    if (snapshot.windowsListed > 1) {
        const auto &other = snapshot.windows[1 + index % (snapshot.windowsListed - 1)];
        char extra[24];
        std::snprintf(extra, sizeof(extra), "+%d%s OPEN%s", shownCount(snapshot.windowsOpen - 1),
                      snapshot.windowsOpen > 100 ? "+" : "", snapshot.windowsUnknown ? "?" : "");
        text(c, 16, 98, extra, ink);
        fittedText(c, 155, 98, 70, other.name, ink, 1, true);
    } else if (snapshot.windowsUnknown) {
        text(c, 16, 98, "CHECK OTHER WINDOWS", ink);
    }
}

void secondaryWindows(Canvas c, const Palette &p, const Snapshot &snapshot, unsigned index, int y, int h) {
    const bool check = snapshot.windowsOpen > 0 || snapshot.windowsUnknown > 0;
    const uint16_t ink = check ? p.windowInk : p.muted;
    card(c, 8, y, 156, h, check ? p.windowSurface : p.surface, p.border);
    sprite(c, 16, y + (h - 9) / 2, windowIcon, 9, 1, ink, check ? p.windowSurface : p.surface);
    const int top = y + (h - 14) / 2;
    if (snapshot.windowsListed > 0) {
        const auto &window = snapshot.windows[index % snapshot.windowsListed];
        char count[12];
        std::snprintf(count, sizeof(count), "%d%s OPEN%s", shownCount(snapshot.windowsOpen),
                      snapshot.windowsOpen > 99 ? "+" : "", snapshot.windowsUnknown ? "?" : "");
        fittedText(c, 31, top, 73, count, ink, 2);
        fittedText(c, 156, top + 3, 60, window.name, ink, 1, true);
    } else {
        roomLabel(c, 30, y + (h - 10) / 2, 132, "CHECK WINDOWS", ink);
    }
}

void coldHero(Canvas c, Theme theme, const Palette &p, const Snapshot &snapshot, int roomIndex) {
    primaryCard(c, theme, 90, p.coldSurface, p.coldInk);
    const Room &room = snapshot.rooms[roomIndex];
    text(c, 16, 21, "COLD ROOM", p.coldInk, 2);
    sprite(c, 138, 18, coldIcon, 9, 2, p.coldInk, p.coldSurface);
    fittedText(c, 16, 44, 141, room.name, p.coldInk, 3);
    temperature(c, 16, 73, 3, 139, room, snapshot.unit, p.coldInk, p.muted);
}

void roomRows(Canvas c, Theme theme, const Palette &p, const Snapshot &snapshot,
              const ColdRooms &cold, int top, int bottom) {
    constexpr int gap = 4;
    const int cellHeight = (bottom - top - gap * 3) / roomCount;
    for (std::size_t i = 0; i < roomCount; ++i) {
        const int y = top + i * (cellHeight + gap);
        const uint16_t ink = cold.marked[i] ? p.coldInk : p.ink;
        const uint16_t fill = cold.marked[i] ? p.coldSurface : p.surface;
        card(c, 8, y, 156, cellHeight, fill, cold.marked[i] ? p.coldInk : p.border);
        if (theme == Theme::ExitArcade) c.fill(10, y + 4, 2, cellHeight - 8, cold.marked[i] ? ink : p.accent);
        roomLabel(c, 16, y + (cold.marked[i] ? 7 : (cellHeight - 10) / 2), 66,
                  snapshot.rooms[i].name, cold.marked[i] ? ink : p.muted);
        if (cold.marked[i]) text(c, 16, y + 20, "COLD", ink);
        temperature(c, 155, y + (cellHeight - 21) / 2, 3, 76,
                    snapshot.rooms[i], snapshot.unit, ink, p.muted, true);
    }
}

void roomGrid(Canvas c, const Palette &p, const Snapshot &snapshot, const ColdRooms &cold,
              int top, int bottom) {
    constexpr int gap = 6;
    constexpr int cellWidth = 75;
    const int cellHeight = (bottom - top - gap) / 2;
    for (std::size_t i = 0; i < roomCount; ++i) {
        const int x = 8 + (i % 2) * (cellWidth + gap);
        const int y = top + (i / 2) * (cellHeight + gap);
        const uint16_t ink = cold.marked[i] ? p.coldInk : p.ink;
        card(c, x, y, cellWidth, cellHeight, cold.marked[i] ? p.coldSurface : p.surface,
             cold.marked[i] ? p.coldInk : p.border);
        const int contentTop = y + (cellHeight - 39) / 2;
        roomLabel(c, x + 7, contentTop, cellWidth - 14, snapshot.rooms[i].name,
                  cold.marked[i] ? ink : p.muted);
        temperature(c, x + 7, contentTop + 17, 2, cellWidth - 14, snapshot.rooms[i],
                    snapshot.unit, ink, p.muted);
        if (cold.marked[i]) text(c, x + 7, contentTop + 37, "COLD", ink);
    }
}

void showRooms(Canvas c, Theme theme, const Palette &p, const Snapshot &snapshot,
               const ColdRooms &cold, int top, int bottom) {
    if (theme == Theme::PocketHouse) {
        roomGrid(c, p, snapshot, cold, top, bottom);
    } else {
        roomRows(c, theme, p, snapshot, cold, top, bottom);
    }
}

void showConnection(Canvas c, Theme theme, const Palette &p, Connection connection) {
    const char *label = "WAITING FOR DATA";
    switch (connection) {
        case Connection::Wifi: label = "WI-FI OFFLINE"; break;
        case Connection::Broker: label = "HOME OFFLINE"; break;
        case Connection::Stale: label = "DATA OUTDATED"; break;
        case Connection::Live:
        case Connection::Waiting: break;
    }
    primaryCard(c, theme, 74, p.surface, p.border);
    fittedText(c, 16, 36, 140, label, p.ink, 2);
}

}  // namespace

bool hasRotatingWindows(const Snapshot &snapshot) {
    // In winter the oldest window stays visible while other names can rotate.
    return snapshot.windowsListed > (snapshot.winter ? 2 : 1);
}

void drawDashboard(Canvas c, Theme theme, Connection connection,
                   const Snapshot &snapshot, unsigned windowIndex) {
    const Palette &p = theme == Theme::PocketHouse ? pocket : theme == Theme::ExitArcade ? arcade : night;
    c.fill(0, 0, width, height, p.background);
    if (connection != Connection::Live) {
        showConnection(c, theme, p, connection);
        return;
    }

    const ColdRooms cold = compareRooms(snapshot);
    const bool checkWindows = snapshot.windowsOpen > 0 || snapshot.windowsUnknown > 0;
    if (snapshot.winter && snapshot.windowsListed > 0) {
        windowHero(c, theme, p, snapshot, windowIndex);
        showRooms(c, theme, p, snapshot, cold, 122, 275);
        secondaryLights(c, p, snapshot, 283, 27);
    } else if (cold.coldest >= 0) {
        coldHero(c, theme, p, snapshot, cold.coldest);
        showRooms(c, theme, p, snapshot, cold, 106, checkWindows ? 259 : 275);
        if (checkWindows) {
            secondaryLights(c, p, snapshot, 266, 21);
            secondaryWindows(c, p, snapshot, windowIndex, 290, 21);
        } else {
            secondaryLights(c, p, snapshot, 283, 27);
        }
    } else {
        lightHero(c, theme, p, snapshot);
        showRooms(c, theme, p, snapshot, cold, 74, checkWindows ? 274 : 310);
        if (checkWindows) secondaryWindows(c, p, snapshot, windowIndex, 280, 30);
    }
}

}  // namespace home_pixel
