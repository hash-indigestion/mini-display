#include "display.h"

#include <algorithm>
#include <esp_attr.h>
#include <esp_check.h>
#include <esp_lcd_panel_io.h>
#include <esp_lcd_panel_ops.h>
#include <esp_lcd_panel_vendor.h>
#include <esp_log.h>
#include <driver/ledc.h>
#include <driver/spi_master.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

namespace home_pixel {
namespace {

constexpr char tag[] = "display";
constexpr int spiClockPin = 7;
constexpr int spiMosiPin = 6;
constexpr int csPin = 14;
constexpr int dcPin = 15;
constexpr int resetPin = 21;
constexpr int backlightPin = 22;
constexpr int xOffset = 34;
constexpr int stripRows = 16;
DMA_ATTR uint16_t strip[width * stripRows];

esp_lcd_panel_handle_t panel = nullptr;
SemaphoreHandle_t stripSent = nullptr;

bool transferDone(esp_lcd_panel_io_handle_t, esp_lcd_panel_io_event_data_t *, void *context) {
    BaseType_t woken = pdFALSE;
    xSemaphoreGiveFromISR(static_cast<SemaphoreHandle_t>(context), &woken);
    return woken == pdTRUE;
}

esp_err_t initPanel() {
    spi_bus_config_t bus{};
    bus.sclk_io_num = spiClockPin;
    bus.mosi_io_num = spiMosiPin;
    bus.miso_io_num = -1;
    bus.quadwp_io_num = -1;
    bus.quadhd_io_num = -1;
    bus.max_transfer_sz = sizeof(strip);
    ESP_RETURN_ON_ERROR(spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO), tag, "SPI init");

    esp_lcd_panel_io_handle_t io = nullptr;
    esp_lcd_panel_io_spi_config_t config{};
    config.cs_gpio_num = csPin;
    config.dc_gpio_num = dcPin;
    config.pclk_hz = 40000000;
    config.lcd_cmd_bits = 8;
    config.lcd_param_bits = 8;
    config.trans_queue_depth = 1;
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_io_spi(SPI2_HOST, &config, &io), tag, "LCD SPI IO");
    stripSent = xSemaphoreCreateBinary();
    if (!stripSent) return ESP_ERR_NO_MEM;
    esp_lcd_panel_io_callbacks_t callbacks{};
    callbacks.on_color_trans_done = transferDone;
    ESP_RETURN_ON_ERROR(esp_lcd_panel_io_register_event_callbacks(io, &callbacks, stripSent),
                        tag, "LCD callback");

    esp_lcd_panel_dev_config_t model{};
    model.reset_gpio_num = resetPin;
    model.rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB;
    model.bits_per_pixel = 16;
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_st7789(io, &model, &panel), tag, "ST7789 init");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_reset(panel), tag, "LCD reset");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_init(panel), tag, "LCD start");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_mirror(panel, true, true), tag, "LCD 180-degree rotation");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_invert_color(panel, true), tag, "LCD inversion");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_set_gap(panel, xOffset, 0), tag, "LCD offset");
    return esp_lcd_panel_disp_on_off(panel, true);
}

esp_err_t initBacklight(unsigned brightness) {
    ledc_timer_config_t timer{};
    timer.speed_mode = LEDC_LOW_SPEED_MODE;
    timer.duty_resolution = LEDC_TIMER_8_BIT;
    timer.timer_num = LEDC_TIMER_0;
    timer.freq_hz = 5000;
    timer.clk_cfg = LEDC_AUTO_CLK;
    ESP_RETURN_ON_ERROR(ledc_timer_config(&timer), tag, "Backlight timer");
    ledc_channel_config_t light{};
    light.gpio_num = backlightPin;
    light.speed_mode = LEDC_LOW_SPEED_MODE;
    light.channel = LEDC_CHANNEL_0;
    light.timer_sel = LEDC_TIMER_0;
    light.duty = std::min(brightness, 50u) * 255 / 100;
    return ledc_channel_config(&light);
}

}  // namespace

bool beginDisplay(unsigned brightness) {
    return initPanel() == ESP_OK && initBacklight(brightness) == ESP_OK;
}

void showDashboard(Theme theme, Connection connection, const Snapshot &snapshot, unsigned windowIndex) {
    static_assert(height % stripRows == 0, "Display strips must cover the image exactly");
    for (int row = 0; row < height; row += stripRows) {
        drawDashboard({strip, row, stripRows}, theme, connection, snapshot, windowIndex);
        // ST7789 SPI expects each 16-bit pixel's high byte first.
        for (auto &pixel : strip) pixel = __builtin_bswap16(pixel);
        const auto result = esp_lcd_panel_draw_bitmap(panel, 0, row, width, row + stripRows, strip);
        if (result != ESP_OK) {
            ESP_LOGE(tag, "Frame transfer failed: %s", esp_err_to_name(result));
            return;
        }
        xSemaphoreTake(stripSent, portMAX_DELAY);
    }
}

}  // namespace home_pixel
