#include "dashboard.h"
#include "display.h"
#include "payload.h"

#if __has_include("secrets.h")
#include "secrets.h"
#else
#include "secrets.example.h"
#endif

#include <atomic>
#include <cstring>
#include <driver/gpio.h>
#include <esp_event.h>
#include <esp_log.h>
#include <esp_netif.h>
#include <esp_timer.h>
#include <esp_wifi.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>
#include <mqtt_client.h>
#include <nvs_flash.h>

namespace {

using namespace home_pixel;

constexpr char tag[] = "home-pixel";
constexpr auto bootPin = GPIO_NUM_9;
constexpr unsigned themeCount = 3;
constexpr uint32_t wifiRetryMs = 5000;
constexpr uint32_t windowCycleMs = 3500;
constexpr uint32_t debounceMs = 35;

struct Update {
    Snapshot snapshot;
    uint32_t session = 0;
    uint32_t atMs = 0;
};

QueueHandle_t inbox = nullptr;
std::atomic<bool> wifiOnline{false};
// Odd values identify an active subscription. Reconnection advances the
// session so an update from a previous connection cannot become live again.
std::atomic<uint32_t> session{0};
uint8_t incoming[mqttBufferBytes];
int totalBytes = 0;
int receivedBytes = 0;
esp_mqtt_client_handle_t client = nullptr;

uint32_t nowMs() {
    return static_cast<uint32_t>(esp_timer_get_time() / 1000);
}

void receive(esp_mqtt_event_handle_t message) {
    if (message->current_data_offset == 0) {
        totalBytes = 0;
        receivedBytes = 0;
        constexpr int topicLength = sizeof(config::mqttTopic) - 1;
        if (message->retain || message->topic_len != topicLength || !message->topic ||
            std::memcmp(message->topic, config::mqttTopic, topicLength) != 0 ||
            message->total_data_len <= 0 ||
            message->total_data_len >= static_cast<int>(sizeof(incoming))) return;
        totalBytes = message->total_data_len;
    }
    if (!totalBytes || !message->data || message->current_data_offset != receivedBytes ||
        message->data_len <= 0 || message->data_len > totalBytes - receivedBytes) {
        totalBytes = 0;
        return;
    }
    std::memcpy(incoming + receivedBytes, message->data, message->data_len);
    receivedBytes += message->data_len;
    if (receivedBytes != totalBytes) return;

    Update update;
    if (parseSnapshot(incoming, totalBytes, update.snapshot)) {
        update.session = session.load();
        update.atMs = nowMs();
        xQueueOverwrite(inbox, &update);
    } else {
        ESP_LOGW(tag, "Ignored invalid Home Pixel snapshot");
    }
    totalBytes = 0;
}

void mqttEvent(void *, esp_event_base_t, int32_t eventId, void *eventData) {
    auto message = static_cast<esp_mqtt_event_handle_t>(eventData);
    switch (eventId) {
        case MQTT_EVENT_CONNECTED:
            if (esp_mqtt_client_subscribe(client, config::mqttTopic, 0) >= 0) {
                session.fetch_or(1);
                ESP_LOGI(tag, "Requested subscription to %s", config::mqttTopic);
            } else {
                ESP_LOGW(tag, "MQTT subscription failed");
            }
            break;
        case MQTT_EVENT_DISCONNECTED:
            if (session.load() & 1u) session.fetch_add(1);
            totalBytes = 0;
            break;
        case MQTT_EVENT_DATA:
            if ((session.load() & 1u) && wifiOnline.load()) receive(message);
            break;
        case MQTT_EVENT_ERROR:
            ESP_LOGW(tag, "MQTT error; client will retry");
            break;
        default: break;
    }
}

void wifiEvent(void *, esp_event_base_t base, int32_t eventId, void *) {
    if (base == WIFI_EVENT && eventId == WIFI_EVENT_STA_DISCONNECTED) {
        wifiOnline = false;
    } else if (base == IP_EVENT && eventId == IP_EVENT_STA_GOT_IP) {
        wifiOnline = true;
        ESP_LOGI(tag, "Wi-Fi connected");
    }
}

bool startWifi() {
    if (!config::wifiSsid[0]) {
        ESP_LOGW(tag, "Wi-Fi credentials missing. Copy include/secrets.example.h to include/secrets.h.");
        return false;
    }
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    if (!esp_netif_create_default_wifi_sta()) return false;
    wifi_init_config_t wifiDriver = WIFI_INIT_CONFIG_DEFAULT();
    wifiDriver.nvs_enable = 0;
    ESP_ERROR_CHECK(esp_wifi_init(&wifiDriver));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, WIFI_EVENT_STA_DISCONNECTED, wifiEvent, nullptr));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, wifiEvent, nullptr));
    wifi_config_t wifi{};
    static_assert(sizeof(config::wifiSsid) - 1 <= sizeof(wifi.sta.ssid), "Wi-Fi SSID too long");
    static_assert(sizeof(config::wifiPassword) - 1 <= sizeof(wifi.sta.password), "Wi-Fi password too long");
    std::memcpy(wifi.sta.ssid, config::wifiSsid, sizeof(config::wifiSsid) - 1);
    std::memcpy(wifi.sta.password, config::wifiPassword, sizeof(config::wifiPassword) - 1);
    wifi.sta.pmf_cfg.capable = true;
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi));
    ESP_ERROR_CHECK(esp_wifi_start());
    return true;
}

bool startMqtt() {
    esp_mqtt_client_config_t mqtt{};
    mqtt.broker.address.hostname = config::mqttHost;
    mqtt.broker.address.port = config::mqttPort;
    mqtt.broker.address.transport = MQTT_TRANSPORT_OVER_TCP;
    mqtt.credentials.username = config::mqttUser[0] ? config::mqttUser : nullptr;
    mqtt.credentials.authentication.password = config::mqttUser[0] ? config::mqttPassword : nullptr;
    mqtt.session.keepalive = 15;
    mqtt.network.reconnect_timeout_ms = 5000;
    mqtt.network.timeout_ms = 3000;
    mqtt.buffer.size = mqttBufferBytes + sizeof(config::mqttTopic) + 32;
    client = esp_mqtt_client_init(&mqtt);
    if (!client) return false;
    auto error = esp_mqtt_client_register_event(client, MQTT_EVENT_ANY, mqttEvent, nullptr);
    if (error == ESP_OK) error = esp_mqtt_client_start(client);
    if (error == ESP_OK) return true;
    ESP_LOGW(tag, "MQTT start failed: %s", esp_err_to_name(error));
    esp_mqtt_client_destroy(client);
    client = nullptr;
    return false;
}

Connection connection(const Update &update, uint32_t now) {
    if (!wifiOnline.load()) return Connection::Wifi;
    const auto active = session.load();
    if (!(active & 1u)) return Connection::Broker;
    if (update.session != active) return Connection::Waiting;
    if (now - update.atMs >= staleAfterMs) return Connection::Stale;
    return Connection::Live;
}

struct ThemeButton {
    nvs_handle_t nvs = 0;
    bool persistent = false;
    bool raw = false;
    bool stable = false;
    uint32_t changedAt = 0;
    Theme theme = Theme::NightShift;

    void begin() {
        gpio_config_t input{};
        input.pin_bit_mask = 1ULL << bootPin;
        input.mode = GPIO_MODE_INPUT;
        input.pull_up_en = GPIO_PULLUP_ENABLE;
        ESP_ERROR_CHECK(gpio_config(&input));
        persistent = nvs_flash_init() == ESP_OK &&
            nvs_open("home-pixel", NVS_READWRITE, &nvs) == ESP_OK;
        uint8_t saved = 0;
        if (persistent && nvs_get_u8(nvs, "theme", &saved) == ESP_OK && saved < themeCount) {
            theme = static_cast<Theme>(saved);
        }
    }

    bool cycleOnPress(uint32_t now) {
        const bool pressed = gpio_get_level(bootPin) == 0;
        if (pressed != raw) {
            raw = pressed;
            changedAt = now;
        }
        if (raw == stable || now - changedAt < debounceMs) return false;
        stable = raw;
        if (!stable) return false;
        const auto next = (static_cast<unsigned>(theme) + 1) % themeCount;
        theme = static_cast<Theme>(next);
        if (persistent && nvs_set_u8(nvs, "theme", next) == ESP_OK) nvs_commit(nvs);
        return true;
    }
};

}  // namespace

extern "C" void app_main() {
    ThemeButton button;
    button.begin();
    const bool displayReady = beginDisplay(config::backlightPercent);
    if (!displayReady) ESP_LOGE(tag, "LCD initialization failed");
    inbox = xQueueCreate(1, sizeof(Update));
    if (!inbox) {
        ESP_LOGE(tag, "Could not allocate snapshot queue");
        return;
    }

    Update latest;
    Connection previous = Connection::Wifi;
    if (displayReady) showDashboard(button.theme, previous, latest.snapshot, 0);
    const bool wifiConfigured = startWifi();
    bool mqttStarted = false;
    uint32_t lastWifiAttempt = nowMs() - wifiRetryMs;
    uint32_t lastMqttStart = nowMs() - wifiRetryMs;
    uint32_t lastWindowChange = nowMs();
    unsigned windowIndex = 0;

    while (true) {
        const auto now = nowMs();
        if (wifiConfigured && !wifiOnline.load() && now - lastWifiAttempt >= wifiRetryMs) {
            esp_wifi_connect();
            lastWifiAttempt = now;
        }
        if (wifiOnline.load() && !mqttStarted && now - lastMqttStart >= wifiRetryMs) {
            mqttStarted = startMqtt();
            lastMqttStart = now;
        }
        bool redraw = button.cycleOnPress(now);
        if (xQueueReceive(inbox, &latest, 0) == pdTRUE) redraw = true;
        const auto current = connection(latest, nowMs());
        if (current != previous) {
            if (current == Connection::Live) {
                windowIndex = 0;
                lastWindowChange = now;
            }
            previous = current;
            redraw = true;
        }
        if (current == Connection::Live && hasRotatingWindows(latest.snapshot) &&
            now - lastWindowChange >= windowCycleMs) {
            ++windowIndex;
            lastWindowChange = now;
            redraw = true;
        }
        if (displayReady && redraw) showDashboard(button.theme, current, latest.snapshot, windowIndex);
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
