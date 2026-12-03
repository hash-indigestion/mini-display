#include "payload.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <memory>

#if __has_include(<cJSON.h>)
#include <cJSON.h>
#else
#include <cjson/cJSON.h>
#endif

namespace home_pixel {
namespace {

const cJSON *field(const cJSON *object, const char *name) {
    return cJSON_GetObjectItemCaseSensitive(object, name);
}

bool boundedInt(const cJSON *input, int &value, int max = 100000) {
    if (!cJSON_IsNumber(input)) return false;
    const double number = input->valuedouble;
    if (!std::isfinite(number) || number < 0 || number > max || std::floor(number) != number) return false;
    value = static_cast<int>(number);
    return true;
}

bool copyLabel(const cJSON *input, char (&output)[labelLength + 1]) {
    const char *label = cJSON_GetStringValue(input);
    if (!label || !*label) return false;
    for (std::size_t i = 0; i < labelLength && label[i]; ++i) {
        const auto ch = static_cast<unsigned char>(label[i]);
        output[i] = ch < 32 || ch > 126 ? '?' : static_cast<char>(ch);
    }
    return true;
}

}  // namespace

bool parseSnapshot(const uint8_t *payload, std::size_t length, Snapshot &snapshot) {
    if (!length || length >= mqttBufferBytes) return false;
    char json[mqttBufferBytes];
    if (std::memchr(payload, 0, length)) return false;
    std::memcpy(json, payload, length);
    json[length] = '\0';
    const std::unique_ptr<cJSON, decltype(&cJSON_Delete)> document(
        cJSON_ParseWithLengthOpts(json, length + 1, nullptr, true), cJSON_Delete);
    const auto *root = document.get();
    int version = 0;
    if (!cJSON_IsObject(root) || !boundedInt(field(root, "v"), version) || version != 1) return false;

    Snapshot next;
    if (!boundedInt(field(root, "windows_open"), next.windowsOpen) ||
        !boundedInt(field(root, "windows_unknown"), next.windowsUnknown) ||
        !boundedInt(field(root, "overdue"), next.overdue, next.windowsOpen) ||
        !boundedInt(field(root, "lights_on"), next.lightsOn) ||
        !boundedInt(field(root, "lights_unknown"), next.lightsUnknown)) return false;

    const auto *winter = field(root, "winter");
    if (!cJSON_IsBool(winter) && !cJSON_IsNull(winter)) return false;
    next.winterKnown = cJSON_IsBool(winter);
    next.winter = cJSON_IsTrue(winter);
    if (!next.winter && next.overdue) return false;

    const char *unit = cJSON_GetStringValue(field(root, "unit"));
    if (!unit || (std::strcmp(unit, "C") != 0 && std::strcmp(unit, "F") != 0)) return false;
    next.unit = unit[0];

    const auto *windows = field(root, "windows");
    const auto expected = std::min(static_cast<std::size_t>(next.windowsOpen), windowListLimit);
    if (!cJSON_IsArray(windows) || static_cast<std::size_t>(cJSON_GetArraySize(windows)) != expected) {
        return false;
    }
    const cJSON *item = nullptr;
    cJSON_ArrayForEach(item, windows) {
        auto &window = next.windows[next.windowsListed++];
        if (!copyLabel(field(item, "name"), window.name) ||
            !boundedInt(field(item, "minutes"), window.minutes, 5256000)) return false;
    }

    const auto *rooms = field(root, "rooms");
    if (!cJSON_IsArray(rooms) || cJSON_GetArraySize(rooms) != roomCount) return false;
    std::size_t i = 0;
    cJSON_ArrayForEach(item, rooms) {
        auto &room = next.rooms[i++];
        const auto *value = field(item, "temperature");
        if (!copyLabel(field(item, "name"), room.name)) return false;
        const auto *coldBelow = field(item, "cold_below_c");
        if (coldBelow) {
            if (!cJSON_IsNumber(coldBelow) || !std::isfinite(coldBelow->valuedouble) ||
                coldBelow->valuedouble < -150 || coldBelow->valuedouble > 150) return false;
            room.coldBelowCelsius = static_cast<float>(coldBelow->valuedouble);
        }
        if (cJSON_IsNull(value)) continue;
        if (!cJSON_IsNumber(value) || !std::isfinite(value->valuedouble) ||
            value->valuedouble < -150 || value->valuedouble > 200) return false;
        room.temperature = static_cast<float>(value->valuedouble);
        room.available = true;
    }

    snapshot = next;
    return true;
}

}  // namespace home_pixel
