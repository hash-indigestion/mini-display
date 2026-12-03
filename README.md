# Home Pixel

A read-only Home Assistant display for the **Waveshare ESP32-C6-LCD-1.47** and the **ESP32-C6-LCD-1.47-M** header variant. Home Assistant reads your Zigbee2MQTT entities and publishes one dashboard snapshot to your existing LAN MQTT broker every 10 seconds. The ESP32 subscribes over Wi‑Fi.

Open `preview/index.html` to compare the three designs using sample data. The previews were drawn with the firmware's 172 × 320 renderer.

| Design | Layout |
| --- | --- |
| **Night Shift** | Midnight blue with stacked readings |
| **Pocket House** | Warm cream with four room tiles |
| **Exit Arcade** | Plum with high-contrast status colors |

Tap **BOOT** after the device starts to cycle through the designs. The board saves the selection to flash.

## Connect Home Assistant

1. Install the **Season** integration under **Settings → Devices & services**. Choose **Meteorological** for calendar-month seasons, or **Astronomical** if you prefer the solstices and equinoxes. The integration uses your Home Assistant location to determine the hemisphere. Find its entity ID, usually `sensor.season`. [Home Assistant Season](https://www.home-assistant.io/integrations/season/)
2. Copy `home-assistant/home_pixel.yaml` to `/config/packages/home_pixel.yaml`. If you already use packages, follow your existing include layout. Otherwise add the following under your existing `homeassistant:` key in `configuration.yaml`.

   ```yaml
   homeassistant:
     packages: !include_dir_named packages
   ```

3. Edit the package variables. Find your IDs in **Developer tools → States**.

   | Variable | What to set |
   | --- | --- |
   | `windows` | One entry per physical window contact. Use the `binary_sensor.*` entity where `on` means open. |
   | `rooms` | Four `climate.*` TRVs in the desired order. Verify each exposes `current_temperature`, the measured temperature. |
   | `season_entity` | The ID of your Season sensor. |
   | `unit` | `C` or `F`, matching the temperatures Home Assistant exposes. |
   | `lights` | Leave as `[]` to count detected `light.*` entities. To define the precise leaving-home list, enter individual light entities and any `switch.*` entities that control lights. |
   | `light_exclude` | Entity IDs to omit. List Zigbee2MQTT light groups if they duplicate individual lights. Home Assistant groups that expose an `entity_id` member list are skipped in automatic mode. |

   Give windows and rooms display names of up to 10 characters using letters, numbers, spaces or hyphens.

4. Check the configuration under **Developer tools → YAML**, then restart Home Assistant. Under **Settings → Devices & services → MQTT → Configure**, use **Listen to a topic** on `home/pixel/status/v1`. A JSON snapshot should appear within 10 seconds. [Home Assistant packages](https://www.home-assistant.io/docs/configuration/packages/) · [Home Assistant MQTT](https://www.home-assistant.io/integrations/mqtt/)

### Set room temperature thresholds

The sample bedroom accepts 16°C from 22:00 until 07:00 in Home Assistant's local time. Change the hours under that room's `night` settings to match your heating schedule. The schedule covers midnight when the start time is later than the end time.

```yaml
- name: Bedroom
  entity: climate.bedroom_trv
  night: {start: "22:00", end: "07:00", cold_below_c: 16}
```

Add `cold_below_c` directly to a room to set its regular threshold. Add a `night` block to override it during those hours. Write thresholds in Celsius, even when the display uses Fahrenheit. A reading equal to a configured threshold is accepted. Rooms without an active override use the default 18°C rule.

To upgrade an installation, transfer your entity IDs and other settings into the updated Home Assistant package, restart Home Assistant, then upload the updated firmware. The package publishes thresholds for the display and leaves TRV schedules under Home Assistant's control.

## Build and flash

The display is oriented for mounting with the USB cable coming in from above.

1. Copy `include/secrets.example.h` to `include/secrets.h`. Set the Wi‑Fi SSID and password, the broker's LAN IP or DNS name, and the MQTT credentials. The example uses MQTT over TCP on port 1883 for a trusted LAN. If your broker supports topic ACLs, the board's account only needs subscribe access to `home/pixel/status/v1`. Keep `include/secrets.h` local. The build stores these credentials in the firmware image.
2. Connect the board with a USB data cable. Open the project in PlatformIO and select **Upload**, or run these commands from the project directory with PlatformIO Core installed.

   ```sh
   pio run
   pio run -t upload
   pio device monitor
   ```

   If PlatformIO selects the wrong port, use `pio device list` and add `--upload-port PORT` to the upload command. If the board does not enter download mode, hold BOOT, press and release RESET, then release BOOT and retry. [Waveshare flashing guide](https://docs.waveshare.com/ESP32-C6-LCD-1.47/Firmware-Flashing)

   The project uses ESP-IDF 5.5. With a native ESP-IDF 5.5 toolchain, the equivalent commands are `idf.py set-target esp32c6` and `idf.py -p PORT flash monitor`. Flashing replaces the installed firmware.

## Read the display

- **Open windows in winter** appear first, with the longest-open window and its elapsed time. After more than 600 seconds, the banner changes to **Close window** on the next 10-second update. If more are open, the names of up to 11 others rotate in the banner while the longest-open window stays visible. Outside winter, open windows appear in a smaller row.
- **Cold rooms** are highlighted when they cross their active threshold and are at least 2°C colder than the median of the other measured rooms. At least two other readings are needed. The default rule includes 18°C. Fahrenheit uses equivalent thresholds. The coldest qualifying room takes the top spot when there is no winter window alert.
- **Lights and temperatures** fill the screen when there is no winter window or cold-room alert. The lights-on count stays in a smaller row during an alert. A missing measured TRV value appears as dashes. Missing light or window states show a check message or a question mark next to the known count.
- **Connection** shows a short status message and hides readings if the connection drops or Home Assistant stops publishing for 35 seconds. MQTT snapshots are sent without retention and the board ignores retained copies.

Window time comes from each contact's current `last_changed` in Home Assistant. Its age can reset if the contact reports unavailable or Home Assistant recreates the state after a restart.

Hardware reference for the 172 × 320 ST7789 panel and the GPIO mapping. [Waveshare ESP32-C6-LCD-1.47 documentation](https://docs.waveshare.com/ESP32-C6-LCD-1.47)

MQTT-to-display reference supplied with the project request. [djraval ESP32-C6-LCD-1.47 template](https://github.com/djraval/ESP32-C6-LCD-1.47-Template)
